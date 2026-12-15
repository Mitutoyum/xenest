local HttpService = game:GetService("HttpService")
local RobloxReplicatedStorage = game:GetService("RobloxReplicatedStorage")

local Utils = load_module("core/utils")
local Context = load_module("core/context")
local Container = load_module("core/container")

local Queue = load_module("core/bridge/queue")
local Stream = load_module("core/bridge/stream")
local Session = load_module("core/bridge/session")
local Listeners = load_module("core/bridge/listeners")

local msgpack = load_module("third_party/msgpack")

local Bridge = {}
Bridge.session = Session.new(
	Context.WINDOW_SIZE,
	Context.BUFFER_SIZE
)

Bridge.initialized = false
Bridge.established = false

Bridge.send_queue = Queue.new()
Bridge.receive_queue = Queue.new()

Bridge.listeners = {}
Bridge.requests = {}
Bridge.streams = {}

function Bridge:Initialize()
	if self.initialized then return true end
	self.initialized = true

	task.spawn(function()
		while self.initialized do
			while self.send_queue:size() > 0 and (self.session.outgoing_seq - self.session.outgoing_ack) < Context.WINDOW_SIZE do
				local message = self.send_queue:pop()
				local buffer_index = (self.session.outgoing_seq % Context.WINDOW_SIZE) + 1

				buffer.writestring(self.session.outgoing_buffers[buffer_index], 0, message)
				self.session.outgoing_len[buffer_index] = #message
					
				self.session.outgoing_seq += 1
			end

			task.wait()
		end
	end)

	task.spawn(function()
        while self.initialized do
			while self.session.incoming_ack < self.session.incoming_seq do
				local buffer_index = (self.session.incoming_ack % Context.WINDOW_SIZE) + 1
				local len = self.session.incoming_len[buffer_index]

				if len > 0 then
					local message = buffer.readstring(self.session.incoming_buffers[buffer_index], 0, len)

					-- warn("Buffer Index: "..buffer_index)
					-- warn("Message: "..message)

					self.receive_queue:push(message)
				end

				self.session.incoming_ack += 1
			end

			task.wait()
		end
    end)

	task.spawn(function()
        while self.initialized do
            local message = self.receive_queue:pop()
            if message then
				task.spawn(self.OnMessageReceived, self, message)
            end

			task.wait()
        end
    end)

	for _, listener in pairs(Listeners) do
		for action, callback in pairs(listener) do
			self:RegisterListener(action, callback)
		end
	end

	Container.flag.Value = tostring(self.session):split(" ")[2]
	Container.flag.Name = "Injected"
	Container.flag.Parent = RobloxReplicatedStorage

	local start = os.clock()
	local timeout = 5
	
	while self.initialized and not self.established do
		if os.clock() - start > timeout then
			self:Shutdown()
			return false
		end

		task.wait(0.1)
	end

	return self.established
end

function Bridge:Shutdown()
	self.established = false
	self.initialized = false
	self.listeners = {}
end

function Bridge:RegisterListener(action, callback)
	Utils:Assert(typeof(action) == "string", "invalid argument #1 to 'Bridge:RegisterListener' (string expected, got " .. typeof(action) .. ")", 2)
	Utils:Assert(typeof(callback) == "function", "invalid argument #2 to 'Bridge:RegisterListener' (function expected, got " .. typeof(callback) .. ")", 2)

	self.listeners[action] = callback
end

function Bridge:UnregisterListener(action)
	Utils:Assert(typeof(action) == "string", "invalid argument #1 to 'Bridge:UnregisterListener' (string expected, got " .. typeof(action) .. ")", 2)
	
	self.listeners[action] = nil
end

function Bridge:CreateStream(id)
	Utils:Assert(self.initialized, "bridge is not initialized", 2)

    id = id or HttpService:GenerateGUID(false)
    local stream = Stream.new(id, self)

    self.streams[id] = stream

    return stream
end

function Bridge:CloseStream(stream)
	Utils:Assert(typeof(stream) == "string" or typeof(stream) == "table", "invalid argument #1 to 'Bridge:CloseStream' (string or table expected, got " .. typeof(stream) .. ")", 2)

	local id = type(stream) == "table" and stream.id or stream

	if self.streams[id] then
		self.streams[id] = nil
	end
end

function Bridge:Send(data)
	Utils:Assert(self.initialized, "bridge is not initialized", 2)
	Utils:Assert(typeof(data) == "table" or typeof(data) == "string", "invalid argument #1 to 'Bridge:Send' (table or string expected, got " .. typeof(data) .. ")", 2)

	if typeof(data) == "table" then
		local success, data_or_error = pcall(function()
			return msgpack.encode(data)
		end)
		
		Utils:Assert(success, "invalid data", 2)

		data = data_or_error
	end

	self.send_queue:push(data)
end

function Bridge:SendAndReceive(message, timeout)
	Utils:Assert(self.initialized, "bridge is not initialized", 2)
	Utils:Assert(typeof(message) == "table" or typeof(message) == "string", "invalid argument #1 to 'Bridge:SendAndReceive' (table or string expected, got " .. typeof(data) .. ")", 2)

	timeout = timeout or 5
	Utils:Assert(typeof(timeout) == "number", "invalid argument #2 to 'Bridge:SendAndReceive' (number expected, got " .. typeof(timeout) .. ")", 2)

	if typeof(message) == "string" then 
		local success, message_or_error = pcall(function()
			return msgpack.decode(message)
		end)

		Utils:Assert(success, "invalid data", 2)
	
		message = message_or_error
	end

	local id = Utils:GetRandomString(16)
	message.id = id
	message.type = "request"
	
	local thread = coroutine.running()
	self.requests[id] = thread

	self:Send(message)

	task.delay(timeout, function()
		if self.requests[id] == thread then
			self.requests[id] = nil
			task.spawn(thread, nil, "timeout waiting for response")
		end
	end)

	return coroutine.yield()
end

function Bridge:OnMessageReceived(buffer)
	local success, message_or_error = pcall(function()
		return msgpack.decode(buffer)
	end)

	if not success or typeof(message_or_error) ~= "table" then 
		return 
	end
		
	local message = message_or_error

	if not message.type then
        return
    end

    if message.type == "response" then
        if not message.id then			
            return
        end

        local thread = self.requests[message.id]

        if thread then
            self.requests[message.id] = nil
            task.spawn(thread, message)
        end

        return
    end

    if message.type == "stream" then
        if not message.id then
            return
        end

        local stream = self.streams[message.id]

        if stream then
            stream.queue:push(message)
            return
        end
    elseif message.type ~= "request" then
        return
    end

	if not message.action then 
		return
	end

	local callback = self.listeners[message.action]
	
	if callback then
		callback(self, message)
	end
end

return Bridge
local Queue = load_module("core/bridge/queue")
local Utils = load_module("core/utils")

local Stream = {} 
Stream.__index = Stream

function Stream.new(id, bridge)
	local self = setmetatable({}, Stream)

	self.id = id
	self.bridge = bridge
	self.is_closed = false
	self.queue = Queue.new()

	return self
end

function Stream:Send(message)
	Utils:Assert(not self.is_closed, "stream is closed", 2)
	Utils:Assert(typeof(message) == "table" or typeof(message) == "string", "invalid argument #1 to 'Stream:Send' (table or string expected, got " .. typeof(message) .. ")", 2)

	if typeof(message) == "string" then
		local success, result = pcall(function()
			return msgpack.decode(message)
		end)
		
		Utils:Assert(success, "invalid data", 2)

		message = result
	end

	message.type = "stream"
	message.id = self.id

	self.bridge:Send(message)
end

function Stream:Receive(timeout)
	timeout = timeout or 5
	Utils:Assert(typeof(timeout) == "number", "invalid argument #1 to 'Stream:Receive' (number expected, got " .. typeof(timeout) .. ")", 2)

	if self.is_closed then
		return nil, "stream is closed"
	end

	if self.queue:size() > 0 then
		return self.queue:pop()
	end

	local start_time = os.clock()
	
	while os.clock() - start_time < timeout do
		if self.is_closed then
			return nil, "stream is closed"
		end

		if self.queue:size() > 0 then
			return self.queue:pop()
		end

		task.wait()
	end

	return nil, "timeout waiting for response"
end

function Stream:Notify()
	self:Send({})
end

function Stream:Wait(timeout)
	local message, err = self:Receive(timeout)

	if err then
		return false, err
	end

	return true
end

function Stream:Close()
	if self.is_closed then
		return
	end

	self.is_closed = true
	self.bridge:CloseStream(self.id)
end

function Stream:IsClosed()
	return self.is_closed
end

return Stream
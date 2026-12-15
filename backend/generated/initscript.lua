task.spawn(function()local modules = {
	["core"] = {
		["bridge"] = {
			["init"] = function(load_module)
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
			end,
			["listeners"] = {
				["establish"] = function(load_module)
					local Context = load_module("core/context")
					
					local function establish(Bridge, data)
						local response = {}
						response.type = "response"
					
						if not data.process_id or not data.executor_name or not data.executor_version then
							response.message = "missing required fields"
							response.success = false
						else
							Context.PROCESS_ID = data.process_id
							Context.EXECUTOR_NAME = data.executor_name
							Context.EXECUTOR_VERSION = data.executor_version
							Context.USER_AGENT = data.user_agent
					
							Bridge.established = true
							
							response.success = true
						end
					
						if data.id then 
							response.id = data.id
							return Bridge:Send(response)
						end
					
					end
					
					return {
						["establish"] = establish
					}
				end,
				["execute"] = function(load_module)
					local Sandbox = load_module("core/sandbox")
					local Utils = load_module("core/utils")
					
					local function execute(Bridge, data)
						if data.type ~= "stream" or not data.id then return end
					
						local stream = Bridge:CreateStream(data.id)
					
						if not data.amount then
							stream:Send({
								["message"] = "missing required fields",
								["success"] = false
							})
					
							stream:Close()
							return
						end
						
						local modules = {}
					
						for i = 0, data.amount - 1 do
							local module = Utils:GetRandomModule()
							module.Name = Utils:GetRandomString(8)
							table.insert(modules, module)
						end
					
						stream:Send({
							["modules"] = tostring(modules):split(" ")[2]
						})
					
						if not stream:Receive() then
							stream:Close()
							return
						end
					
						local loads = {}
					
						for _, module in pairs(modules) do
							local load = require(module)
					
							if typeof(load) == "function" then
								table.insert(loads, load)
							end
						end
					
						stream:Notify()
						stream:Wait()
					
						for _, module in pairs(modules) do
							module:Destroy()
						end
					
						for _, load in pairs(loads) do
							if typeof(load) == "function" then
								-- local thread = coroutine.create(load)
					
								-- Bridge:SendAndReceive({
								-- 	["action"] = "setthreadidentity",
								-- 	["identity"] = 8,
								-- 	["thread"] = tostring(thread):split(" ")[2]
								-- })
					
								local thread = Sandbox:Apply(load)
					
								task.spawn(thread)
							end
						end
						
						stream:Close()
					end
					
					return {
						["execute"] = execute
					}
				end,
				["get_storage"] = function(load_module)
					local Container = load_module("core/container")
					
					local function get_storage(Bridge, data)
						if not data.id then return end
					
						local response = {}
						response.type = "response"
						response.id = data.id
					
						response.storage = tostring({ Container.storage }):split(" ")[2]
						response.success = true
						Bridge:Send(response)
					end
					
					return {
						["get_storage"] = get_storage
					}
				end,
				["print"] = function(load_module)
					local Utils = load_module("core/utils")
					
					--[[
					LEVELS:
					0 - print
					1 - info
					2 - warn
					3 - error
					]]
					
					--[[Bridge:RegisterListener("print", function(data)
						local content = data.content or nil
						local level = data.level or 0
					
						if level == 0 then
							print(content)
						elseif level == 1 then
							-- todo
						elseif level == 2 then
							warn(content)
						elseif level == 3 then
							task.spawn(error, content, 1)
						end
					end)]]
					
					return {
						["print"] = function(Bridge, data)
							local content = data.content or nil
							local level = data.level or 0
					
							if level == 0 then
								print(content)
							elseif level == 1 then
								-- todo
							elseif level == 2 then
								warn(content)
							elseif level == 3 then
								task.spawn(error, content, 1)
							end
						end
					}
				end,
				["pushinstance"] = function(load_module)
					local msgpack = load_module("third_party/msgpack")
					
					local ref = {}
					
					local function pushinstance(Bridge, data)
						if not data.id then return end
					
						local stream = Bridge:CreateStream(data.id)
					
						if not data.amount or data.insert_to_pushtable == nil then
							stream:Send({
								["message"] = "missing required fields",
								["success"] = false
							})
					
							Bridge:CloseStream(stream)
							return
						end
					
						-- local userdatas = {}
					
						-- for i = 1, data.amount do
						-- 	local userdata = newproxy()
						-- 	table.insert(userdatas, tostring(userdata):split(" ")[2])
						-- end
					
						print(data.amount)
						
					
						local userdatas = table.create(data.amount)
					
						for i = 1, data.amount do
							userdatas[i] = newproxy()
						end
					
						ref[1] = userdatas
					
						print(#userdatas)
					
					
						local placeholder = table.create(2)
					
						-- stream:Send({
						-- 	["buffer"] = tostring(buffer.fromstring(msgpack.encode(userdatas))):split(" ")[2],
						-- 	["placeholder"] = tostring(placeholder):split(" ")[2]
						-- })
					
						stream:Send({
							["userdatas"] = tostring(userdatas):split(" ")[2],
							["placeholder"] = tostring(placeholder):split(" ")[2]
						})
					
						-- while true do
						-- 	local response, err = stream:Receive()
					
						-- 	print("hello")
					
					    --     if not response then
						-- 		print("no")
					    --         Bridge:CloseStream(stream)
					    --         error(err, 2)
					    --     end
					
						-- 	print("yes")
						-- 	print(response.invalid_userdatas)
						-- 	if response.invalid_userdatas == 0 then
						-- 		break
						-- 	end
					
					
					
						-- 	local replacements = {}
					
						-- 	for i = 1, response.invalid_userdatas do
						-- 		local userdata = newproxy()
						-- 		table.insert(replacements, tostring(userdata):split(" ")[2])
						-- 	end
					
						-- 	stream:Send({
						-- 		["buffer"] = tostring(buffer.fromstring(msgpack.encode(replacements))):split(" ")[2],
						-- 	})
						-- end
					
						local success, err = stream:Wait()
					
						if not success then
							Bridge:CloseStream(stream)
							error(err, 2)
						end
					
						local metatable = placeholder[1]["Instance"]
					
						if not metatable then
							stream:Send({
								["message"] = "instance metatable not found",
								["success"] = false
							})
							Bridge:CloseStream(stream)
							return
						end
					
						if data.insert_to_pushtable then
							for i = 1, data.amount do
								placeholder[2][data.id .. "_" .. i] = 1
							end
						end
					
						stream:Send({
							["metatable"] = tostring(metatable):split(" ")[2],
							["success"] = true
						})
					
						Bridge:CloseStream(stream)
					end
					
					return {
						["pushinstance"] = pushinstance
					}
				end,
			},
			["queue"] = function(load_module)
				local Queue = {}
				Queue.__index = Queue
				
				function Queue.new()
					local self = setmetatable({}, Queue)
				
					self.data = {}
					self.read = 1
					self.write = 1
				
					return self
				end
				
				function Queue:push(value)
					self.data[self.write] = value
					self.write += 1
				end
				
				function Queue:pop()
					if self.read >= self.write then
						return nil
					end
					
					local value = self.data[self.read]
					self.data[self.read] = nil
					self.read += 1
				
					return value
				end
				
				function Queue:size()
					return self.write - self.read
				end
				
				return Queue
			end,
			["session"] = function(load_module)
				local Session = {}
				Session.__index = Session
				
				function Session.new(window_size, buffer_size)
				    local self = setmetatable({}, Session)
				
				    self.outgoing_buffers = {}
				    self.outgoing_len = {}
				    self.outgoing_seq = 0
				    self.outgoing_ack = 0
				
				    self.incoming_buffers = {}
				    self.incoming_len = {}
				    self.incoming_seq = 0
				    self.incoming_ack = 0
				
				    for i = 1, window_size do
				        self.outgoing_buffers[i] = buffer.create(buffer_size)
				        self.outgoing_len[i] = 0
				
				        self.incoming_buffers[i] = buffer.create(buffer_size)
				        self.incoming_len[i] = 0
				    end
				
				    return self
				end
				
				return Session
			end,
			["stream"] = function(load_module)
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
			end,
		},
		["container"] = function(load_module)
			local Container = {}
			
			Container.storage = Instance.new("Folder")
			Container.flag = Instance.new("StringValue")
			
			return Container
		end,
		["context"] = function(load_module)
			local HttpService = game:GetService("HttpService")
			
			local Context = {}
			
			Context.PROCESS_ID = nil
			Context.EXECUTOR_NAME = nil
			Context.EXECUTOR_VERSION = nil
			Context.USER_AGENT = nil
			
			Context.WINDOW_SIZE = 16
			Context.BUFFER_SIZE = 5000
			
			return Context
		end,
		["error_handler"] = function(load_module)
			local CoreGui = game:GetService("CoreGui")
			
			local ErrorHandler = {}
			
			local MODULE = "CoreGui.RobloxGui.Modules.PlayerList.PlayerListManager"
			local ERROR_PREFIX = "[Roblox][" .. MODULE .. "]"
			local STACK_MODULE = "Script '" .. MODULE .. "'"
			
			local function OnDescendantAdded(descendant)
				if descendant.ClassName ~= "Frame" or descendant.Parent.Name ~= "ClientLog" or descendant.Name == "WindowingPadding" then
					return
				end
			
				local msg = descendant:FindFirstChild("msg")
				if not msg then
					return
				end
			
				local lines = {}
			
				for _, line in ipairs(string.split(msg.Text, "\n")) do
					if line:find(STACK_MODULE, 1, true) then
						continue
					end
			
					local s, e = line:find(ERROR_PREFIX, 1, true)
					if s then
						local rest = line:sub(e + 1):gsub("^%s+", "")
			
						if rest:sub(1, 1) == "|" then
							rest = rest:sub(2)
						else
							rest = (rest:gsub("^(.-)|:", "[string '%1']:"))
						end
			
						line = line:sub(1, s - 1) .. rest
					else
						line = line:gsub("Script '|([^']*)'", "Script '%1'")
						line = line:gsub("Script '([^']*)|'", "Script [string '%1']")
					end
			
					table.insert(lines, line)
				end
			
				msg.Text = table.concat(lines, "\n")
			end
			
			function ErrorHandler.Initialize()
				while task.wait(0.1) do
					local DevConsoleMaster = CoreGui:FindFirstChild("DevConsoleMaster")
			
					if not DevConsoleMaster then
						continue
					end
			
					local DevConsoleWindow = DevConsoleMaster:FindFirstChild("DevConsoleWindow")
			
					if not DevConsoleWindow then
						continue
					end
			
					local DevConsoleUI = DevConsoleWindow:FindFirstChild("DevConsoleUI")
			
					if not DevConsoleUI then
						continue
					end
			
					DevConsoleUI.DescendantAdded:Connect(OnDescendantAdded)
					break;
				end
			end
			
			return ErrorHandler
		end,
		["sandbox"] = function(load_module)
			local HttpService = game:GetService("HttpService")
			local Utils = load_module("core/utils")
			
			local Sandbox = {}
			Sandbox.environment = {
				_G = {},
				shared = {}
			}
					
			function Sandbox:Initialize()
				local libraries = load_module("libraries")
				for _, library in pairs(libraries) do
					for i, v in pairs(library) do
						self.environment[i] = v
					end
				end
			
				local setthreadidentity = load_module("libraries/reflection/setthreadidentity")
				local hookmetamethod = load_module("libraries/closure/hookmetamethod")
				local getnamecallmethod = load_module("libraries/metatable/getnamecallmethod")
				local request = load_module("libraries/miscellaneous/request")
			
				setthreadidentity(8)
			
				local function HttpGet(url, return_raw)
					if typeof(url) ~= "string" then
						return nil, "invalid argument #1 to 'HttpGet' (string expected, got " .. typeof(url) .. ")"
					end
			
					return_raw = return_raw or true
			
					if typeof(return_raw) ~= "boolean" then
						return nil, "invalid argument #2 to 'HttpGet' (boolean expected, got " .. typeof(return_raw) .. ")"
					end
			
					local response, err = request({
						Url = url,
						Method = "GET",
					})
			
					if err then
						return nil, err
					end
			
					if return_raw then
						return response.Body
					end
			
					return HttpService:JSONDecode(response.Body)
				end
			
				local old_namecall; old_namecall = hookmetamethod(game, "__namecall", function(obj, ...)
					if (obj.ClassName == "DataModel") then
						local namecall = getnamecallmethod()
			
						if namecall == "HttpGet" then
							local args = {...}
							local url = args[1]
							local return_raw = args[2]
			
							local response, err = HttpGet(url, return_raw)
			
							if err then
								error(err, 2)
							end
			
							return response
						end	
					end
			
					return old_namecall(obj, ...)
				end)
			
				local old_index; old_index = hookmetamethod(game, "__index", function(obj, index)
					if obj.ClassName == "DataModel" and index == "HttpGet" then
						return function(self, url, return_raw)
							local response, err = HttpGet(url, return_raw)
			
							if err then
								error(err, 2)
							end
			
							return response
						end
					end
			
					return old_index(obj, index)
				end)
			end
			
			function Sandbox:Apply(load)
				Utils:Assert(typeof(load) == "function", "invalid argument #1 to 'Sandbox:Apply' (function expected, got " .. typeof(load) .. ")", 2)
				local Bridge = load_module("core/bridge")
			
				local thread = coroutine.create(load)
				local old_environment = getfenv()
				local sandboxed_environment = {}
			
				setmetatable(sandboxed_environment, {
					__index = function(obj, key)
						return self.environment[key] or old_environment[key]
					end
				})
			
				local response, err = Bridge:SendAndReceive({
					["action"] = "sandbox_thread",
					["thread"] = tostring(thread):split(" ")[2],
					["sandboxed_environment"] = tostring(sandboxed_environment):split(" ")[2],
				})
			
				if not response then
					return nil, err
				end
			
				if not response.success then
					return nil, response.message
				end
			
				setfenv(load, setmetatable({}, {
					__index = sandboxed_environment
				}))
				
				Bridge:SendAndReceive({
					["action"] = "setthreadidentity",
					["identity"] = 8,
					["thread"] = tostring(thread):split(" ")[2]
				})
			
				return thread
			end
			
			return Sandbox
		end,
		["utils"] = function(load_module)
			local CorePackages = game:GetService("CorePackages")
			local HttpService = game:GetService("HttpService")
			local Container = load_module("core/container")
			
			local Utils = {}
			
			function Utils:Assert(condition, message, level)
				if not condition then
					error(message or "assertion failed!", (level or 1) + 1)
				end
			
				return condition
			end
			
			function Utils:RecursiveFind(t, target)
			    for key, value in pairs(t) do
			        if value == target then
			            return key
			        end
			
			        if type(value) == "table" then
			            local found = self:RecursiveFind(value, target)
			
			            if found ~= nil then
			                return found
			            end
			        end
			    end
			
			    return nil
			end
			
			function Utils:FindFirstChildFromPath(path)
			    local current = game
			
			    for name in string.gmatch(path, "[^.]+") do
			        if name ~= "game" then
			            current = current:FindFirstChild(name)
			
			            if not current then
			                return nil
			            end
			        end
			    end
			
			    return current
			end
			
			function Utils:GetRandomString(length)
				local characters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
				local result = ""
			
				for i = 1, length do
					local index = math.random(1, #characters)
					result ..= characters:sub(index, index)
				end
			
				return result
			end
			
			function Utils:GetRandomModule()
				local children = CorePackages.Packages:GetChildren()
				local module = nil
			
				while not module or module.ClassName ~= "ModuleScript" do
					module = children[math.random(#children)]
				end
			
				return module:Clone()
			end
			
			return Utils
		end,
	},
	["libraries"] = {
		["closure"] = {
			["checkcaller"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function checkcaller()
					local response, err = Bridge:SendAndReceive({
						["action"] = "checkcaller",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.is_caller
				end
				
				return checkcaller
			end,
			["clonefunction"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function clonefunction(closure)
					local clone = function() end
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "clonefunction",
						["target"] = tostring(closure):split(" ")[2],
						["clone"] = tostring(clone):split(" ")[2],
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return clone
				end
				
				return clonefunction
			end,
			["getfunctionhash"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getfunctionhash(closure)
					local response, err = Bridge:SendAndReceive({
						["action"] = "getfunctionhash",
						["target"] = tostring(closure):split(" ")[2],
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.hash
				end
				
				return getfunctionhash
			end,
			["hookfunction"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function hookfunction(target, hook) -- non perfect hookfunction
					local stream = Bridge:CreateStream()
				
					stream:Send({
						["action"] = "hookfunction",
						["target"] = tostring(target):split(" ")[2],
						["hook"] = tostring(hook):split(" ")[2],
					})
				
					local response, err = stream:Receive()
				
					if not response then
						Bridge:CloseStream(stream)
						return nil, err
					end
				
					if not response.success then
						Bridge:CloseStream(stream)
						return nil, response.message
					end
				
					local pair = response.pair
				
					if pair == "L->L" then
						local clone = function() end
				
						stream:Send({
							["clone"] = tostring(clone):split(" ")[2]
						})
				
						local success, err = stream:Wait()
				
						Bridge:CloseStream(stream)
						
						if not success then
							return nil, err
						end
				
						return clone
					elseif pair == "L->C" then
						local placeholder = table.create(1)
				
						stream:Send({
							["thread"] = tostring(coroutine.running()):split(" ")[2],
							["placeholder"] = tostring(placeholder):split(" ")[2]
						})
				
						local success, err = stream:Wait()
				
						if not success then
							Bridge:CloseStream(stream)
							return nil, err
						end
				
						local gt = placeholder[1]
						local clone = function() end
						local wrapper = function(...) callback(...) end
				
						do
							local env = { callback = hook }
				
							setmetatable(env, {
								__index = gt
							})
				
							setfenv(wrapper, env)
						end
				
						stream:Send({
							["clone"] = tostring(clone):split(" ")[2],
							["wrapper"] = tostring(wrapper):split(" ")[2]
						})
				
						local success, err = stream:Wait()
				
						Bridge:CloseStream(stream)
				
						if not success then
							return nil, err
						end
				
						return clone
					end
				
					Bridge:CloseStream(stream)
				end
				
				return hookfunction
			end,
			["hookmetamethod"] = function(load_module)
				local getrawmetatable = load_module("libraries/metatable/getrawmetatable")
				local setreadonly = load_module("libraries/metatable/setreadonly")
				local hookfunction = load_module("libraries/closure/hookfunction")
				
				local function hookmetamethod(object, metamethod_name, hook)
				    local mt, err = getrawmetatable(object)
				
				    if err then
				        return nil, err
				    end
				    
				    local metamethod = mt[metamethod_name]
				
				    if not metamethod or typeof(metamethod) ~= "function" then
				        return nil, "invalid metamethod"
				    end
				
				    local err = setreadonly(mt, false)
				    
				    if err then
				        return nil, err
				    end
				
				    mt[metamethod_name] = hook -- we cant use hookfunction here due to metamethods being C closures and hookfunction doesnt support C pairs yet
				
				    setreadonly(mt, true)
				
				    return metamethod
				end
				
				return hookmetamethod
			end,
			["init"] = function(load_module)
				local Utils = load_module("core/utils")
				
				local checkcaller = load_module("libraries/closure/checkcaller")
				local clonefunction = load_module("libraries/closure/clonefunction")
				local getfunctionhash = load_module("libraries/closure/getfunctionhash")
				local hookfunction = load_module("libraries/closure/hookfunction")
				local hookmetamethod = load_module("libraries/closure/hookmetamethod")
				local iscclosure = load_module("libraries/closure/iscclosure")
				local isexecutorclosure = load_module("libraries/closure/isexecutorclosure")
				local islclosure = load_module("libraries/closure/islclosure")
				local loadstring = load_module("libraries/closure/loadstring")
				local newlclosure = load_module("libraries/closure/newlclosure")
				local restorefunction = load_module("libraries/closure/restorefunction")
				
				local Closure = {}
				
				function Closure.checkcaller()
					local is_caller, err = checkcaller()
				
					if err then
						error(err, 2)
					end
				
					return is_caller
				end
				
				function Closure.hookfunction(target, hook) -- non perfect hookfunction
					Utils:Assert(typeof(target) == "function", "invalid argument #1 to 'hookfunction' (function expected, got " .. typeof(target) .. ")", 2)
					Utils:Assert(typeof(hook) == "function", "invalid argument #2 to 'hookfunction' (function expected, got " .. typeof(hook) .. ")", 2)
				
					local clone, err = hookfunction(target, hook)
				
					if err then
						error(err, 2)
					end
				
					return clone
				end
				
				function Closure.hookmetamethod(object, metamethod_name, hook) -- non perfect
					Utils:Assert(typeof(metamethod_name) == "string", "invalid argument #2 to 'hookmetamethod' (string expected, got " .. typeof(metamethod_name) .. ")", 2)
					Utils:Assert(typeof(hook) == "function", "invalid argument #3 to 'hookmetamethod' (function expected, got " .. typeof(hook) .. ")", 2)
				
					local original, err = hookmetamethod(object, metamethod_name, hook)
				
					if err then
						error(err, 2)
					end
				
					return original
				end
				
				function Closure.restorefunction(closure)
					Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'restorefunction' (function expected, got " .. typeof(closure) .. ")", 2)
				
					local err = restorefunction(closure)
				
					if err then
						error(err, 2)
					end
				end
				
				function Closure.clonefunction(closure)
					Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'clonefunction' (function expected, got " .. typeof(closure) .. ")", 2)
				
					local clone, err = clonefunction(closure)
				
					if err then
						error(err, 2)
					end
				
					return clone
				end
				
				function Closure.getfunctionhash(closure)
					Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'getfunctionhash' (function expected, got " .. typeof(closure) .. ")", 2)
				
					local hash, err = getfunctionhash(closure)
				
					if err then
						error(err, 2)
					end
				
					return hash
				end
				
				
				function Closure.iscclosure(closure)
					Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'iscclosure' (function expected, got " .. typeof(closure) .. ")", 2)
				
					local is_c, err = iscclosure(closure)
				
					if err then
						error(err, 2)
					end
				
					return is_c
				end
				
				function Closure.islclosure(closure)
					Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'islclosure' (function expected, got " .. typeof(closure) .. ")", 2)
				
					local is_l, err = islclosure(closure)
				
					if err then
						error(err, 2)
					end
				
					return is_l
				end
				
				function Closure.isexecutorclosure(closure)
					Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'isexecutorfunction' (function expected, got " .. typeof(closure) .. ")", 2)
				
					local is_executor, err = isexecutorclosure(closure)
				
					if err then
						error(err, 2)
					end
				
					return is_executor
				end
				
				function Closure.newlclosure(closure)
					Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'newlclosure' (function expected, got " .. typeof(closure) .. ")", 2)
				
					return newlclosure(closure)
				end
				
				function Closure.loadstring(source, chunk_name)
					Utils:Assert(typeof(source) == "string", "invalid argument #1 to 'loadstring' (string expected, got " .. typeof(source) .. ") ", 2)
				
					if chunk_name ~= nil then
						Utils:Assert(typeof(chunk_name) == "string", "invalid argument #2 to 'loadstring' (string expected, got " .. typeof(chunk_name) .. ") ", 2)
					end
				
					local chunk, err, is_sys_err = loadstring(source, chunk_name)
				
					if is_sys_err then
						error(err, 2)
					end
				
					return chunk, err
				end
				
				-- not possible externally without shellcode
				-- function Closure.newcclosure(closure)
				-- 	Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'newcclosure' (function expected, got " .. typeof(closure) .. ")", 2)
				
				-- end
				
				return Closure
			end,
			["iscclosure"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function iscclosure(closure)
					local response, err = Bridge:SendAndReceive({
						["action"] = "iscclosure",
						["closure"] = tostring(closure):split(" ")[2],
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.iscclosure
				end
				
				return iscclosure
			end,
			["isexecutorclosure"] = function(load_module)
				local Utils = load_module("core/utils")
				local Bridge = load_module("core/bridge")
				local Sandbox = load_module("core/sandbox")
				
				local function isexecutorclosure(closure)
					if table.find(Sandbox.environment, closure) then
				    	return true
					end
				
					local placeholder = table.create(1)
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "getrenv",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					local renv = placeholder[1]
				
					if Utils:RecursiveFind(renv, closure) then
						return false
					end
				
					return true
				end
				
				return isexecutorclosure
			end,
			["islclosure"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function islclosure(closure)
					local response, err = Bridge:SendAndReceive({
						["action"] = "iscclosure",
						["closure"] = tostring(closure):split(" ")[2],
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return not response.iscclosure
				end
				
				return islclosure
			end,
			["loadstring"] = function(load_module)
				local Bridge = load_module("core/bridge")
				local Utils = load_module("core/utils")
				
				local function loadstring(source, chunk_name)
					chunk_name = chunk_name or Utils:GetRandomString(8)
				
					local stream = Bridge:CreateStream()
				
					local module = Utils:GetRandomModule()
					module.Name = (chunk_name ~= nil) and (chunk_name .. "|") or ("|" .. chunk_name)
				
					stream:Send({
						["action"] = "loadstring",
						["placeholder"] = tostring({ module, source }):split(" ")[2]
					})
				
					local response, err = stream:Receive()
				
					if not response then
						Bridge:CloseStream(stream)
						return nil, err, true
					end
				
					if not response.success then
						Bridge:CloseStream(stream)
						return nil, '[script "'..chunk_name..'"]' .. response.message, false
					end
				
					local load = require(module)
					
					stream:Notify()
					
					local success, err = stream:Wait()
				
					module:Destroy()
				
					Bridge:CloseStream(stream)
				
					if not success then
						return nil, err, true
					end
				
					setfenv(load, getfenv(debug.info(2, 'f')))
				
					return load
				end
				
				return loadstring
			end,
			["newlclosure"] = function(load_module)
				local function newlclosure(closure)
					local function wrapper(...)
						return closure(...)
					end
				
					return wrapper
				end
				
				return newlclosure
			end,
			["restorefunction"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function restorefunction(closure)
					local response, err = Bridge:SendAndReceive({
						["action"] = "restorefunction",
						["target"] = tostring(closure):split(" ")[2]
					})
				
					if not response then
						return err
					end
				
					if not response.success then
						return response.message
					end
				end
				
				return restorefunction
			end,
		},
		["compression"] = {
			["init"] = function(load_module)
				local lz4 = load_module("third_party/lz4")
				
				local Compression = {}
				Compression.lz4 = {}
				
				function Compression.lz4compress(...)
				    return lz4.compress(...) 
				end
				
				function Compression.lz4decompress(...)
				    return lz4.decompress(...) 
				end
				
				function Compression.lz4.compress(...)
				    return lz4.compress(...) 
				end
				
				function Compression.lz4.decompress(...)
				    return lz4.decompress(...) 
				end
				
				return Compression
			end,
		},
		["cryptography"] = {
			["init"] = function(load_module)
				local base64encode = load_module("libraries/encoding/base64encode")
				local base64decode = load_module("libraries/encoding/base64decode")
				
				local Cryptography = {}
				Cryptography.crypt = {}
				Cryptography.crypt.base64 = {}
				
				function Cryptography.crypt.base64.encode(data)
					return base64encode(data)
				end
				 
				function Cryptography.crypt.base64.decode(data)
					return base64decode(data)
				end
				
				function Cryptography.crypt.base64encode(data)
					return base64encode(data)
				end
				 
				function Cryptography.crypt.base64decode(data)
					return base64decode(data)
				end
				
				function Cryptography.crypt.base64_encode(data)
					return base64encode(data)
				end
				 
				function Cryptography.crypt.base64_decode(data)
					return base64decode(data)
				end
				
				return Cryptography
			end,
		},
		["debug"] = {
			["getconstant"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getconstant(closure, index)
					if typeof(closure) == "number" then
				        if closure < 1 then
				            return nil, "level must be positive"
				        end
				
						local f = debug.info(closure + 1, "f")
				
						if not f then
							return nil, "level out of range"
						end
				
						closure = f
					end
				
					local placeholder = table.create(1)
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "getconstant",
						["closure"] = tostring(closure):split(" ")[2],
						["index"] = index,
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					local constant = placeholder[1]
				
					return constant
				end
				
				return getconstant
			end,
			["getconstants"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getconstants(closure)
					if typeof(closure) == "number" then
				        if closure < 1 then
				            return nil, "level must be positive"
				        end
				
						local f = debug.info(closure + 1, "f")
				
						if not f then
							return nil, "level out of range"
						end
				
						closure = f
					end
				
					local stream = Bridge:CreateStream()
				
					stream:Send({
						["action"] = "getconstants",
						["closure"] = tostring(closure):split(" ")[2]
					})
				
					local response, err = stream:Receive()
				
					if not response then
						Bridge:CloseStream(stream)
						return nil, err
					end
				
					if not response.success then
						Bridge:CloseStream(stream)
						return nil, response.message
					end
				
					if response.size == 0 then
						Bridge:CloseStream(stream)
						return {}
					end
				
					local constants = table.create(response.size)
				
					stream:Send({
						["placeholder"] = tostring(constants):split(" ")[2]
					})
					
					local success, err = stream:Wait()
				
					Bridge:CloseStream(stream)
				
					if not success then
						return nil, err
					end
				
					return constants
				end
				
				return getconstants
			end,
			["getproto"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getproto(closure, index, activated)
					if typeof(closure) == "number" then
				        if closure < 1 then
				            return nil, "level must be positive"
				        end
				
						local f = debug.info(closure + 1, "f")
				
						if not f then
							return nil, "level out of range"
						end
				
						closure = f
					end
				
					local stream = Bridge:CreateStream()
				
					local request = {
						["action"] = "getproto",
						["closure"] = tostring(closure):split(" ")[2],
						["index"] = index,
						["activated"] = activated
					}
				
					if not activated then
						local placeholder = { function() end }
				
						request["placeholder"] = tostring(placeholder):split(" ")[2]
				
						stream:Send(request)
				
						local response, err = stream:Receive()
				
						if not response then
							Bridge:CloseStream(stream)
							return nil, err
						end
				
						if not response.success then
							Bridge:CloseStream(stream)
							return nil, response.message
						end
						
						local proto = placeholder[1]
						
						return proto
					else
						request["thread"] = tostring(coroutine.running()):split(" ")[2]
				
						stream:Send(request)
				
						local response, err = stream:Receive()
				
						if not response then
							Bridge:CloseStream(stream)
							return nil, err
						end
				
						if not response.success then
							Bridge:CloseStream(stream)
							return nil, response.message
						end
				
						if response.size == 0 then
							Bridge:CloseStream(stream)
							return {}
						end
				
						local protos = table.create(response.size)
				
						stream:Send({
							["placeholder"] = tostring(protos):split(" ")[2]
						})
				
						local success, err = stream:Wait() 
				
						Bridge:CloseStream(stream)
				
						if not success then
							return nil, err
						end
				
						return protos
					end
				end
				
				return getproto
			end,
			["getprotos"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getprotos(closure)
					if typeof(closure) == "number" then
				        if closure < 1 then
				            return nil, "level must be positive"
				        end
				
						local f = debug.info(closure + 1, "f")
				
						if not f then
							return nil, "level out of range"
						end
				
						closure = f
					end
				
					local stream = Bridge:CreateStream()
				
					stream:Send({
						["action"] = "getprotos",
						["closure"] = tostring(closure):split(" ")[2]
					})
				
					local response, err = stream:Receive()
				
				    if not response then
				        Bridge:CloseStream(stream)
				        return nil, err
				    end
				
				    if not response.success then
				        Bridge:CloseStream(stream)
				        return nil, response.message
				    end
				
					if response.size == 0 then
						Bridge:CloseStream(stream)
						return {}
					end
				
					local protos = table.create(response.size, function() end)
				
					stream:Send({
						["placeholder"] = tostring(protos):split(" ")[2]
					})
				
					local success, err = stream:Wait() 
				
					Bridge:CloseStream(stream)
				
					if not success then
						return nil, err
					end
				
					return protos
				end
				
				return getprotos
			end,
			["getstack"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getstack(level, index)
					index = index or 0
				
					local closure = debug.info(level + 1, "f")
				
					if not closure then
						return nil, "level out of range"
					end
				
					local stream = Bridge:CreateStream()
				
					local request = {
						["action"] = "getstack",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
						["closure"] = tostring(closure):split(" ")[2],
						["level"] = level + 2,
						["index"] = index
					}
				
					if index >= 1 then
						local placeholder = table.create(1)
				
						request["placeholder"] = tostring(placeholder):split(" ")[2]
				
						stream:Send(request)
				
						local response, err = stream:Receive()
				
						if not response then
							Bridge:CloseStream(stream)
							return nil, err
						end
				
						if not response.success then
							Bridge:CloseStream(stream)
							return nil, response.message
						end
				
						local stack = placeholder[1]
				
						return stack
					else
						stream:Send(request)
				
						local response, err = stream:Receive()
				
						if not response then
							Bridge:CloseStream(stream)
							return nil, err
						end
				
						if not response.success then
							Bridge:CloseStream(stream)
							return nil, response.message
						end
				
						if response.size == 0 then
							Bridge:CloseStream(stream)
							return {}
						end
					
						local stack = table.create(response.size)
				
						stream:Send({
							["placeholder"] = tostring(stack):split(" ")[2]
						})
				
						local success, err = stream:Wait() 
				
						Bridge:CloseStream(stream)
				
						if not success then
							return nil, err
						end
				
						return stack
					end
				end
				
				return getstack
			end,
			["getupvalue"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getupvalue(closure, index)
					if typeof(closure) == "number" then
				        if closure < 1 then
				            return nil, "level must be positive"
				        end
				
						local f = debug.info(closure + 1, "f")
				
						if not f then
							return nil, "level out of range"
						end
				
						closure = f
					end
				
					local placeholder = table.create(1)
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "getupvalue",
						["closure"] = tostring(closure):split(" ")[2],
						["index"] = index,
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					local upvalue = placeholder[1]
				
					return upvalue
				end
				
				return getupvalue
			end,
			["getupvalues"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getupvalues(closure)
					if typeof(closure) == "number" then
				        if closure < 1 then
				            return nil, "level must be positive"
				        end
				
						local f = debug.info(closure + 1, "f")
				
						if not f then
							return nil, "level out of range"
						end
				
						closure = f
					end
				
					local stream = Bridge:CreateStream()
				
					stream:Send({
						["action"] = "getupvalues",
						["closure"] = tostring(closure):split(" ")[2]
					})
				
					local response, err = stream:Receive()
				
					if not response then
						Bridge:CloseStream(stream)
						return nil, err
					end
				
					if not response.success then
						Bridge:CloseStream(stream)
				        return nil, response.message
					end
				
					if response.size == 0 then
						Bridge:CloseStream(stream)
						return {}
					end
					
					local upvalues = table.create(response.size)
				
					stream:Send({
						["placeholder"] = tostring(upvalues):split(" ")[2]
					})
					
					local success, err = stream:Wait() 
				
					Bridge:CloseStream(stream)
				
					if not success then
						return  nil, err
					end
				
					return upvalues
				end
				
				return getupvalues
			end,
			["init"] = function(load_module)
				local Utils = load_module("core/utils")
				
				local getconstant = load_module("libraries/debug/getconstant")
				local getconstants = load_module("libraries/debug/getconstants")
				local getproto = load_module("libraries/debug/getproto")
				local getprotos = load_module("libraries/debug/getprotos")
				local getstack = load_module("libraries/debug/getstack")
				local getupvalue = load_module("libraries/debug/getupvalue")
				local getupvalues = load_module("libraries/debug/getupvalues")
				local setconstant = load_module("libraries/debug/setconstant")
				local setstack = load_module("libraries/debug/setstack")
				local setupvalue = load_module("libraries/debug/setupvalue")
				
				local Debug = {}
				
				Debug.debug = {}
				setmetatable(Debug.debug, {
					__index = debug -- redirect missing functions to the original debug library
				})
				
				function Debug.debug.getconstant(closure, index)
					Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getconstant' (function or number expected, got " .. typeof(closure) .. ")", 2)
					Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.getconstant' (number expected, got " .. typeof(index) .. ")", 2)
					Utils:Assert(index >= 1, "index must be positive", 2)
				
					local constant, err = getconstant(closure, index)
				
					if err then
						error(err, 2)
					end
				
					return constant
				end
				
				function Debug.debug.getconstants(closure)
					Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getconstants' (function or number expected, got " .. typeof(closure) .. ")", 2)
				
					local constants, err = getconstants(closure)
				
					if err then
						error(err, 2)
					end
				
					return constants
				end
				
				function Debug.debug.getproto(closure, index, activated)
					Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getproto' (function or number expected, got " .. typeof(closure) .. ")", 2)
					Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.getproto' (number expected, got " .. typeof(index) .. ")", 2)
				
					activated = activated or false
					Utils:Assert(typeof(activated) == "boolean", "invalid argument #3 to 'debug.getproto' (boolean expected, got " .. typeof(activated) .. ")", 2)
				
					Utils:Assert(index >= 1, "index must be positive", 2)
				
					local proto, err = getproto(closure, index, activated)
				
					if err then
						error(err, 2)
					end
				
					return proto
				end
				
				function Debug.debug.getprotos(closure)
					Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getprotos' (function or number expected, got " .. typeof(closure) .. ")", 2)
				
					local protos, err = getprotos(closure)
				
					if err then
						error(err, 2)
					end
				
					return protos
				end
				
				function Debug.debug.getstack(level, index)
					Utils:Assert(typeof(level) == "number", "invalid argument #1 to 'debug.getstack' (number expected, got " .. typeof(level) .. ")", 2)
					Utils:Assert(level >= 1, "level must be positive", 2)
				
					if index then
						Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.getstack' (number expected, got " .. typeof(index) .. ")", 2)
						Utils:Assert(index >= 1, "index must be positive", 2)
					end
				
					local stack, err = getstack(level + 1, index)
				
					if err then
						error(err, 2)
					end
				
					return stack
				end
				
				function Debug.debug.getupvalue(closure, index)
					Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getupvalue' (function or number expected, got " .. typeof(closure) .. ")", 2)
					Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.getupvalue' (number expected, got " .. typeof(index) .. ")", 2)
					Utils:Assert(index >= 1, "index must be positive", 2)
				
					local upvalue, err = getupvalue(closure, index)
				
					if err then
						error(err, 2)
					end
				
					return upvalue
				end
				
				function Debug.debug.getupvalues(closure)
					Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getupvalues' (function or number expected, got " .. typeof(closure) .. ")", 2)
				
					local upvalues, err = getupvalues(closure)
					
					if err then
						error(err, 2)
					end
				
					return upvalues
				end
				
				function Debug.debug.setconstant(closure, index, value)
					Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.setconstant' (function or number expected, got " .. typeof(closure) .. ")", 2)
					Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.setconstant' (number expected, got " .. typeof(index) .. ")", 2)
					Utils:Assert(typeof(value) == "number" or typeof(value) == "string" or typeof(value) == "boolean" or value == nil, "invalid argument #3 to 'debug.setconstant' (string or number or boolean or nil expected, got " .. typeof(value) .. ")", 2)
					Utils:Assert(index >= 1, "index must be positive", 2)
				
					local err = setconstant(closure, index, value)
				
					if err then
						error(err, 2)
					end
				end
				
				function Debug.debug.setstack(level, index, value)
					Utils:Assert(typeof(level) == "number", "invalid argument #1 to 'debug.setstack' (number expected, got " .. typeof(level) .. ")", 2)
					Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.setstack' (number expected, got " .. typeof(index) .. ")", 2)
					Utils:Assert(level >= 1, "level must be positive", 2)
					Utils:Assert(index >= 1, "index must be positive", 2)
				
					local err = setstack(level + 1, index, value)
				
					if err then
						error(err, 2)
					end
				end
				
				function Debug.debug.setupvalue(closure, index, value)
					Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getupvalue' (function or number expected, got " .. typeof(closure) .. ")", 2)
					Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.getupvalue' (number expected, got " .. typeof(index) .. ")", 2)
					Utils:Assert(index >= 1, "index must be positive", 2)
				
					local err = setupvalue(closure, index, value)
				
					if err then
						error(err, 2)
					end
				end
				
				return Debug
			end,
			["setconstant"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function setconstant(closure, index, value)
					if typeof(closure) == "number" then
				        if closure < 1 then
				            return nil, "level must be positive"
				        end
				
						local f = debug.info(closure + 1, "f")
				
						if not f then
							return nil, "level out of range"
						end
				
						closure = f
					end
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "setconstant",
						["closure"] = tostring(closure):split(" ")[2],
						["index"] = index,
						["placeholder"] = tostring({ value }):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				end
				
				return setconstant
			end,
			["setstack"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function setstack(level, index, value)
					local closure = debug.info(level + 1, "f")
				
					if not closure then
						return nil, "level out of range"
					end
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "setstack",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
						["closure"] = tostring(closure):split(" ")[2],
						["level"] = level + 2,
						["index"] = index, 
						["placeholder"] = tostring({ value }):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				end
				
				return setstack
			end,
			["setupvalue"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function setupvalue(closure, index, value)
					if typeof(closure) == "number" then
				        if closure < 1 then
				            return nil, "level must be positive"
				        end
				
						local f = debug.info(closure + 1, "f")
				
						if not f then
							return nil, "level out of range"
						end
				
						closure = f
					end
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "setupvalue",
						["closure"] = tostring(closure):split(" ")[2],
						["index"] = index,
						["placeholder"] = tostring({ value }):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				end
				
				return setupvalue
			end,
		},
		["drawing"] = {
			["init"] = function(load_module)
				local drawinglib = load_module("third_party/drawinglib")
				local Drawing = {}
				
				Drawing.Drawing = drawinglib.Drawing
				
				for name, f in drawinglib.functions do
					Drawing[name] = f
				end
				
				return Drawing
			end,
		},
		["encoding"] = {
			["base64decode"] = function(load_module)
				local EncodingService = game:GetService("EncodingService")
				
				local function base64decode(data)
					return buffer.tostring(EncodingService:Base64Decode(buffer.fromstring(data)))
				end
				
				return base64decode
			end,
			["base64encode"] = function(load_module)
				local EncodingService = game:GetService("EncodingService")
				
				local function base64encode(data)
					return buffer.tostring(EncodingService:Base64Encode(buffer.fromstring(data)))
				end
				
				return base64encode
			end,
			["init"] = function(load_module)
				local base64encode = load_module("libraries/encoding/base64encode")
				local base64decode = load_module("libraries/encoding/base64decode")
				
				local Encoding = {}
				Encoding.base64 = {}
				
				function Encoding.base64.encode(data)
					return base64encode(data)
				end
				 
				function Encoding.base64.decode(data)
					return base64decode(data)
				end
				
				function Encoding.base64encode(data)
					return base64encode(data)
				end
				 
				function Encoding.base64decode(data)
					return base64decode(data)
				end
				
				function Encoding.base64_encode(data)
					return base64encode(data)
				end
				 
				function Encoding.base64_decode(data)
					return base64decode(data)
				end
				
				return Encoding
			end,
		},
		["environment"] = {
			["filtergc"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local getgc = load_module("libraries/environment/getgc")
				local getupvalues = load_module("libraries/debug/getupvalues")
				local getconstants = load_module("libraries/debug/getconstants")
				local getfunctionhash = load_module("libraries/closure/getfunctionhash")
				local getrawmetatable = load_module("libraries/metatable/getrawmetatable")
				local isexecutorclosure = load_module("libraries/closure/isexecutorclosure")
				
				-- local function Serialize(value)
				--     local value_type = typeof(value)
				
				--     if value_type == "string" or value_type == "number" or value_type == "boolean" then
				--         return value
				--     end
				
				--     return {
				--         type = value_type,
				--         address = tostring(value):split(" ")[2]
				--     }
				-- end
				
				-- local function filtergc(filter_type, filter_options, return_one)
				-- 	local serialized_options = {}
				
				-- 	local exclude_list = {
				-- 		tostring(filter_options):split(" ")[2],
				-- 		tostring(serialized_options):split(" ")[2]
				-- 	}
				
				-- 	for key, value in filter_options do
				-- 		if typeof(value) == "table" then
				-- 			table.insert(exclude, tostring(value):split(" ")[2])
				-- 		end
				-- 	end
				
				-- 	if filter_type == "table" then
				-- 		if filter_options.Keys then
				-- 			local keys = {}
				
				-- 			for _, key in filter_options.Keys do
				-- 				table.insert(keys, Serialize(key))
				-- 			end
				
				-- 			table.insert(exclude, tostring(keys):split(" ")[2])
				-- 			serialized_options.Keys = keys
				-- 		end
				
				-- 		if filter_options.Values then
				-- 			local values = {}
				
				-- 			for _, value in filter_options.Values do
				-- 				table.insert(values, Serialize(value))
				-- 			end
				
				-- 			table.insert(exclude, tostring(values):split(" ")[2])
				-- 			serialized_options.Values = values
				-- 		end
				
				-- 		if filter_options.KeyValuePairs then
				-- 			local pairs = {}
				
				-- 			for key, value in filter_options.KeyValuePairs do
				-- 				local pair = {
				-- 					Serialize(key),
				-- 					Serialize(value)
				-- 				}
				
				-- 				table.insert(pairs, pair)
				-- 				table.insert(exclude, tostring(pair):split(" ")[2])
				-- 			end
				
				-- 			table.insert(exclude, tostring(pairs):split(" ")[2])
				-- 			serialized_options.KeyValuePairs = pairs
				-- 		end
				
				-- 		if filter_options.Metatable then
				--             if typeof(filter_options.Metatable) ~= "table" then
				--                 return nil, "invalid Metatable option (table expected, got " .. typeof(filter_options.Metatable) .. ")"
				--             end
				
				-- 			serialized_options.Metatable = tostring(filter_options.Metatable):split(" ")[2]
				-- 		end
				-- 	elseif filter_type == "function" then
				-- 		if filter_options.Upvalues then
				-- 			local upvalues = {}
				
				-- 			for _, value in filter_options.Upvalues do
				-- 				table.insert(upvalues, Serialize(value))
				-- 			end
				
				-- 			table.insert(exclude, tostring(upvalues):split(" ")[2])
				-- 			serialized_options.Upvalues = upvalues
				-- 		end
				
				-- 		if filter_options.Constants then
				-- 			local constants = {}
				
				-- 			for _, value in filter_options.Constants do
				-- 				table.insert(constants, Serialize(value))
				-- 			end
				
				-- 			table.insert(exclude, tostring(constants):split(" ")[2])
				-- 			serialized_options.Constants = constants
				-- 		end
				
				-- 		serialized_options.Hash = filter_options.Hash
				
				-- 		if filter_options.IgnoreExecutor == nil then
				-- 			serialized_options.IgnoreExecutor = true
				-- 		else
				--             if typeof(filter_options.IgnoreExecutor) ~= "boolean" then
				--                 return nil, "invalid IgnoreExecutor option (boolean expected, got " .. typeof(filter_options.IgnoreExecutor) .. ")"
				--             end
				
				-- 			serialized_options.IgnoreExecutor = filter_options.IgnoreExecutor
				-- 		end
				-- 	end
				
				-- 	local stream = Bridge:CreateStream()
				
				-- 	stream:Send({
				-- 		["action"] = "filtergc",
				-- 		["thread"] = tostring(coroutine.running()):split(" ")[2],
				-- 		["filter_type"] = filter_type,
				-- 		["filter_options"] = serialized_options,
				-- 		["return_one"] = return_one,
				-- 		["exclude"] = exclude
				-- 	})
				
				-- 	local response, err = stream:Receive()
				
				-- 	if not response then
				-- 		return nil, err
				-- 	end
				
				-- 	if response.size == 0 then
				-- 		Bridge:CloseStream(stream)
						
				-- 		if return_one then
				-- 			return nil
				-- 		end
				
				-- 		return {}
				-- 	end
				
				-- 	local gc = table.create(response.size)
				
				-- 	stream:Send({
				-- 		["placeholder"] = tostring(gc):split(" ")[2]
				-- 	})
				
				-- 	local success, err = stream:Wait()
				-- 	Bridge:CloseStream(stream)
				
				-- 	if not success then
				-- 		return nil, err
				-- 	end
				
				-- 	if return_one then
				-- 		return gc[1]
				-- 	end
				
				-- 	return gc
				-- end
				
				local function filtergc(filter_type, filter_options, return_one)
				    local stream = Bridge:CreateStream()
				
					stream:Send({
						["action"] = "filtergc",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
						["filter_type"] = filter_type
					})
				
					local response, err = stream:Receive()
				
					if not response then
						Bridge:CloseStream(stream)
				        return nil, err
					end
				
					if not response.success then
						Bridge:CloseStream(stream)
						return nil, response.message
					end
				
					if response.size == 0 then
				        Bridge:CloseStream(stream)
				        if return_one then
				            return nil
				        end
				    
						return {}
					end
				
					local gc = table.create(response.size)
				
					stream:Send({
						["placeholder"] = tostring(gc):split(" ")[2]
					})
				
				    local success, err = stream:Wait()
				
				    Bridge:CloseStream(stream)
				
					if not success then
						return nil, err
					end
				
				    if err then
				        return nil, err
				    end
				
				    for i, v in pairs(gc) do
				        print(debug.info(v, "n"))
				    end
				
				    print(debug.info(gc[591], "n"))
				
				    local matches = {}
				
				    for _, gco in pairs(gc) do
				        task.wait(0.5)
				        if typeof(gco) ~= filter_type then
				            continue
				        end
				
				        if typeof(gco) == "function" then
				            if filter_options.Name then
				                local name = debug.info(gco, "n")
				
				                if name ~= filter_options.Name then
				                    continue
				                end
				            end
				
				    --         if filter_options.IgnoreExecutor then
				    --             local is_executor = isexecutorclosure(gco)
				
				    --             if is_executor then
				    --                 continue
				    --             end
				    --         end
				
				    --         if filter_options.Hash then
				    --             local hash = getfunctionhash(gco)
				
				    --             if hash ~= filter_options.Hash then
				    --                 continue
				    --             end
				    --         end
				
				    --         if filter_options.Constants then
				    --             local constants = getconstants(gco)
				
				    --             if not constants then
				    --                 continue
				    --             end
				
				    --             local found = true
				
				    --             for _, constant in constants do
				    --                 if not table.find(filer_options.Constants, constant) then
				    --                     found = false
				    --                     break
				    --                 end
				    --             end
				
				    --             if not found then
				    --                 continue
				    --             end
				    --         end
				
				    --         if filter_options.Upvalues then
				    --             local upvalues = getupvalues(gco)
				
				    --             if not upvalues then
				    --                 continue
				    --             end
				
				    --             local found = true
				
				    --             for _, upvalue in upvalues do
				    --                 if not table.find(filer_options.Upvalues, upvalue) then
				    --                     found = false
				    --                     break
				    --                 end
				    --             end
				
				    --             if not found then
				    --                 continue
				    --             end
				            -- end
				        elseif typeof(gco) == "table" then
				    --         if filter_options.Keys then
				    --             local found = true
				
				    --             for _, key in filter_options.Keys do
				    --                 if not rawget(gco, key) then
				    --                     found = false
				    --                     break
				    --                 end
				    --             end
				
				    --             if not found then
				    --                 continue
				    --             end
				    --         end
				
				    --         if filter_options.Values then
				    --             local found = true
				
				    --             for _, value in filter_options.Values do
				    --                 if not table.find(filer_options.Values, value) then
				    --                     found = false
				    --                     break
				    --                 end
				    --             end
				
				    --             if not found then
				    --                 continue
				    --             end
				    --         end
				
				    --         if filter_options.KeyValuePairs then
				    --             local found = true
				
				    --             for key, value in pairs(filter_options.KeyValuePairs) do
				    --                 if rawget(gco, key) ~= value then
				    --                     found = false
				    --                     break
				    --                 end
				    --             end
				
				    --             if not found then
				    --                 continue
				    --             end
				    --         end
				
				    --         if filter_options.Metatable then
				    --             local metatable = getrawmetatable(gco)
				                
				    --             if metatable ~= filter_options.Metatable then
				    --                 continue
				    --             end
				    --         end
				        end
				
				        if return_one then
				            return gco
				        end
				
				        table.insert(matches, gco)
				    end
				
				    return matches
				end
				
				return filtergc
			end,
			["getgc"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getgc(include_tables)
					include_tables = include_tables or false
					
					local stream = Bridge:CreateStream()
				
					stream:Send({
						["action"] = "getgc",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
						["include_tables"] = include_tables
					})
				
					local response, err = stream:Receive()
				
					if not response then
						Bridge:CloseStream(stream)
				        return nil, err
					end
				
					if not response.success then
						Bridge:CloseStream(stream)
						return nil, response.message
					end
				
					if response.size == 0 then
				        Bridge:CloseStream(stream)
						return {}
					end
				
					local gc = table.create(response.size)
				
					stream:Send({
						["placeholder"] = tostring(gc):split(" ")[2]
					})
				
				    local success, err = stream:Wait()
				
				    Bridge:CloseStream(stream)
				
					if not success then
						return nil, err
					end
				
					return gc
				end
				
				return getgc
			end,
			["getgenv"] = function(load_module)
				local Sandbox = load_module("core/sandbox")
				
				local function getgenv()
					return Sandbox.environment
				end
				
				return getgenv
			end,
			["getreg"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getreg()
					local placeholder = table.create(1)
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "getreg",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
				    local reg = placeholder[1]
				
					return reg
				end
				
				return getreg

			end,
			["getrenv"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getrenv()
					local placeholder = table.create(1)
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "getrenv",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
				    local renv = placeholder[1]
				
					return renv
				end
				
				return getrenv
			end,
			["init"] = function(load_module)
				local Utils = load_module("core/utils")
				
				local filtergc = load_module("libraries/environment/filtergc")
				local getgc = load_module("libraries/environment/getgc")
				local getgenv = load_module("libraries/environment/getgenv")
				local getreg = load_module("libraries/environment/getreg")
				local getrenv = load_module("libraries/environment/getrenv")
				
				local Environment = {}
				
				function Environment.getgenv()
					return getgenv()
				end
				
				function Environment.getgc(include_tables)
					if include_tables ~= nil then
						Utils:Assert(typeof(include_tables) == "boolean", "invalid argument #1 to 'getgc' (boolean expected, got " .. typeof(include_tables) .. ")", 2)
					end
				
					local gc, err = getgc(include_tables)
				
					if err then
						print("yes")
						error(err, 2)
					end
				
					return gc
				end
				
				-- function Environment.filtergc(filter_type, filter_options, return_one)
				-- 	Utils:Assert(typeof(filter_type) == "string", "invalid argument #1 to 'filtergc' (string expected, got " .. typeof(filter_type) .. ")", 2)
				-- 	Utils:Assert(typeof(filter_options) == "table", "invalid argument #2 to 'filtergc' (table expected, got " .. typeof(filter_options) .. ")", 2)
				
				-- 	return_one = return_one or false
				
				-- 	Utils:Assert(typeof(return_one) == "boolean", "invalid argument #3 to 'filtergc' (boolean expected, got " .. typeof(return_one) .. ")", 2)
				
				-- 	filter_options.IgnoreExecutor = filter_options.IgnoreExecutor or true
				
				-- 	local option_types = {
				-- 		Name = "string",
				-- 		Hash = "string",
				-- 		IgnoreExecutor = "boolean",
				-- 		Constants = "table",
				-- 		Upvalues = "table",
				-- 		Keys = "table",
				-- 		Values = "table",
				-- 		KeyValuePairs = "table",
				-- 		Metatable = "table"
				-- 	}
				
				-- 	for option, expected_type in option_types do
				-- 		local value = filter_options[option]
				
				-- 		if value ~= nil then
				-- 			local actual_type = typeof(value)
				
				-- 			Utils:Assert(
				-- 				actual_type == expected_type,
				-- 				"invalid option '" .. option .. "' to 'filtergc' (" .. expected_type .. " expected, got " .. actual_type .. ")",
				-- 				2
				-- 			)
				-- 		end
				-- 	end
				
				
				-- 	local gc, err = filtergc(filter_type, filter_options, return_one)
				
				-- 	if err then
				-- 		error(err, 2)
				-- 	end
				
				-- 	return gc
				-- end
				
				function Environment.getreg()
					local reg, err = getreg()
				
					if err then
						error(err, 2)
					end
				
					return reg
				end
				
				function Environment.getrenv()
					local renv, err = getrenv()
				
					if err then
						error(err, 2)
					end
				
					return renv
				end
				
				return Environment
			end,
		},
		["filesystem"] = {
			["appendfile"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function appendfile(path, content)
					local response, err = Bridge:SendAndReceive({
						["action"] = "appendfile",
						["path"] = path,
						["content"] = tostring({ content }):split(" ")[2]
					})
				
					if not response then
						return err
					end
				
					if not response.success then
						return response.message
					end
				end
				
				return appendfile
			end,
			["delfile"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function delfile(path)
					local response, err = Bridge:SendAndReceive({
						["action"] = "delfile",
						["path"] = path
					})
				
					if not response then
						return err
					end
				
					if not response.success then
						return response.message
					end
				end
				
				return delfile
			end,
			["delfolder"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function delfolder(path)
					local response, err = Bridge:SendAndReceive({
						["action"] = "delfolder",
						["path"] = path
					})
				
					if not response then
						return err
					end
				
					if not response.success then
						return response.message
					end
				end
				
				return delfolder
			end,
			["init"] = function(load_module)
				local Utils = load_module("core/utils")
				
				local appendfile = load_module("libraries/filesystem/appendfile")
				local delfile = load_module("libraries/filesystem/delfile")
				local delfolder = load_module("libraries/filesystem/delfolder")
				local isfile = load_module("libraries/filesystem/isfile")
				local isfolder = load_module("libraries/filesystem/isfolder")
				local listfiles = load_module("libraries/filesystem/listfiles")
				local makefolder = load_module("libraries/filesystem/makefolder")
				local readfile = load_module("libraries/filesystem/readfile")
				local writefile = load_module("libraries/filesystem/writefile")
				
				local Filesystem = {}
				
				function Filesystem.appendfile(path, content)
					Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'appendfile' (string expected, got " .. typeof(path) .. ")", 2)
					Utils:Assert(typeof(content) == "string", "invalid argument #2 to 'appendfile' (string expected, got " .. typeof(content) .. ")", 2)
				
					local err = appendfile(path, content)
				
					if err then
						error(err, 2)
					end
				end
				
				function Filesystem.delfile(path)
					Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'delfile' (string expected, got " .. typeof(path) .. ")", 2)
				
					local err = delfile(path)
				
					if err then
						error(err, 2)
					end
				end
				
				function Filesystem.delfolder(path)
					Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'delfolder' (string expected, got " .. typeof(path) .. ")", 2)
				
					local err = delfolder(path)
				
					if err then
						error(err, 2)
					end
				end
				
				function Filesystem.getcustomasset(path)
					Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'getcustomasset' (string expected, got " .. typeof(path) .. ")", 2)
				
				end
				
				function Filesystem.isfile(path)
					Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'isfile' (string expected, got " .. typeof(path) .. ")", 2)
				
					local is_file, err = isfile(path)
				
					if err then
						error(err, 2)
					end
				
					return is_file
				end
				
				function Filesystem.isfolder(path)
					Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'isfolder' (string expected, got " .. typeof(path) .. ")", 2)
				
					local is_folder, err = isfolder(path)
				
					if err then
						error(err, 2)
					end
				
					return is_folder
				end
				
				function Filesystem.listfiles(path)
					Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'listfiles' (string expected, got " .. typeof(path) .. ")", 2)
				
					local files, err = listfiles(path)
				
					if err then
						error(err, 2)
					end
				
					return files
				end
				
				function Filesystem.loadfile(path)
					Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'loadfile' (string expected, got " .. typeof(path) .. ")", 2)
				
					
				
				end
				
				function Filesystem.makefolder(path)
					Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'makefolder' (string expected, got " .. typeof(path) .. ")", 2)
				
					local err = makefolder(path)
				
					if err then
						error(err, 2)
					end
				end
				
				function Filesystem.readfile(path)
					Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'readfile' (string expected, got " .. typeof(path) .. ")", 2)
				
					local content, err = readfile(path)
				
					if err then
						error(err, 2)
					end
				
					return content
				end
				
				function Filesystem.writefile(path, content)
					Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'writefile' (string expected, got " .. typeof(path) .. ")", 2)
					Utils:Assert(typeof(content) == "string", "invalid argument #2 to 'writefile' (string expected, got " .. typeof(content) .. ")", 2)
				
					local err = writefile(path, content)
				
					if err then
						error(err, 2)
					end
				end
				
				
				
				return Filesystem
			end,
			["isfile"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function isfile(path)
					local response, err = Bridge:SendAndReceive({
						["action"] = "isfile",
						["path"] = path
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.isfile
				end
				
				return isfile
			end,
			["isfolder"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function isfolder(path)
					local response, err = Bridge:SendAndReceive({
						["action"] = "isfolder",
						["path"] = path
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.isfolder
				end
				
				return isfolder
			end,
			["listfiles"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function listfiles(path)
					local response, err = Bridge:SendAndReceive({
						["action"] = "listfiles",
						["path"] = path
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.files
				end
				
				return listfiles
			end,
			["makefolder"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function makefolder(path)
					local response, err = Bridge:SendAndReceive({
						["action"] = "makefolder",
						["path"] = path
					})
				
					if not response then
						return err
					end
				
					if not response.success then
						return response.message
					end
				end
				
				return makefolder
			end,
			["readfile"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function readfile(path)
					local response, err = Bridge:SendAndReceive({
						["action"] = "readfile",
						["path"] = path
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.content
				end
				
				return readfile
			end,
			["writefile"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function writefile(path, content)
					local response, err = Bridge:SendAndReceive({
						["action"] = "writefile",
						["path"] = path,
						["content"] = tostring({ content }):split(" ")[2]
					})
				
					if not response then
						return err
					end
				
					if not response.success then
						return response.message
					end
				end
				
				return writefile
			end,
		},
		["instance"] = {
			["cloneref"] = function(load_module)
				local CollectionService = game:GetService("CollectionService")
				
				local Bridge = load_module("core/bridge")
				local Utils = load_module("core/utils")
				
				local function trigger_pushinstance(object)
					coroutine.resume(coroutine.create(function()
						local bindable = Instance.new("BindableFunction")
				
						bindable.OnInvoke = function(value)
							return value
						end
					
						bindable:Invoke(object)
				
						bindable:Destroy()
					end))
				end
				
				local function cloneref(object)
					local stream = Bridge:CreateStream()
				
					local placeholder = table.create(1)
				
					stream:Send({
						["action"] = "cloneref",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
						["placeholder"] = tostring(placeholder):split(" ")[2],
					})
				
					local response, err = stream:Receive()
				
					Bridge:CloseStream(stream)
				
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
					
					if not placeholder[1] or typeof(placeholder) ~= "table" then
						return nil, "invalid push table"
					end
				
					local pushtable = placeholder[1]
					local cache
				
					for i, v in pairs(pushtable) do
						if v == object then
							cache = i
							pushtable[i] = nil
							break
						end
					end
				
					if not cache then
						return nil, "failed to find object in push table"
					end
				
					trigger_pushinstance(object)
				
					local ref = pushtable[cache]
				
					pushtable[cache] = object
				
					if not ref then
						return nil, "failed to trigger pushinstance"
					end
				
					return ref
				end
				
				return cloneref
			end,
			["compareinstances"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function compareinstances(object1, object2)
					local placeholder = table.create(2)
					placeholder[1] = object1
					placeholder[2] = object2
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "compareinstances",
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.equal
				end
				
				return compareinstances
			end,
			["getinstances"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getinstances()
					local placeholder = table.create(1)
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "getinstances",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
				    local pushtable = placeholder[1]
					local instances = {}
				
					for i, v in pairs(pushtable) do
						if typeof(v) == "Instance" then
							table.insert(instances, v)
						end
					end
				
					return instances
				end
				
				return getinstances
			end,
			["getnilinstances"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local getinstances = load_module("libraries/instance/getinstances")
				
				local function getnilinstances()
				    local instances, err = getinstances()
				
				    if not instances then
				        return nil, err
				    end
				
					local nilinstances = {}
				
					for _, instance in pairs(instances) do
						if typeof(instance) == "Instance" and instance.Parent == nil then
							table.insert(nilinstances, instance)
						end
					end
				
					return nilinstances
				end
				
				return getnilinstances
			end,
			["init"] = function(load_module)
				local Utils = load_module("core/utils")
				
				local cloneref = load_module("libraries/instance/cloneref")
				local compareinstances = load_module("libraries/instance/compareinstances")
				local getinstances = load_module("libraries/instance/getinstances")
				local getnilinstances = load_module("libraries/instance/getnilinstances")
				
				local Instance = {}
				
				function Instance.cloneref(object)
					Utils:Assert(typeof(object) == "Instance", "invalid argument #1 to 'cloneref' (Instance expected, got " .. typeof(object) .. ")", 2)
				
					local ref, err = cloneref(object)
				
					if err then
						error(err, 2)
					end
				
					return ref
				end
				
				function Instance.compareinstances(object1, object2)
					Utils:Assert(typeof(object1) == "Instance", "invalid argument #1 to 'compareinstances' (Instance expected, got " .. typeof(object1) .. ")", 2)
					Utils:Assert(typeof(object2) == "Instance", "invalid argument #2 to 'compareinstances' (Instance expected, got " .. typeof(object2) .. ")", 2)
				
					local equal, err = compareinstances(object1, object2)
				
					if err then
						error(err, 2)
					end
				
					return equal
				end
				
				function Instance.getinstances()
					local instances, err = getinstances()
				
					if err then
						error(err, 2)
					end
				
					return instances
				end
				
				function Instance.getnilinstances()
					local nilinstances, err = getnilinstances()
				
					if err then
						error(err, 2)
					end
				
					return nilinstances
				end
				
				return Instance
			end,
		},
		["metatable"] = {
			["getnamecallmethod"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getnamecallmethod()
					local response, err = Bridge:SendAndReceive({
						["action"] = "getnamecallmethod",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.namecall
				end
				
				return getnamecallmethod
			end,
			["getrawmetatable"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getrawmetatable(object)
					local placeholder = table.create(2)
					placeholder[1] = object
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "getrawmetatable",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
						["placeholder"] = tostring(placeholder):split(" ")[2],
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					local metatable = placeholder[2]
				
					return metatable
				end
				
				return getrawmetatable
			end,
			["init"] = function(load_module)
				local Utils = load_module("core/utils")
				
				local isreadonly = load_module("libraries/metatable/isreadonly")
				local setreadonly = load_module("libraries/metatable/setreadonly")
				local getrawmetatable = load_module("libraries/metatable/getrawmetatable")
				local setrawmetatable = load_module("libraries/metatable/setrawmetatable")
				local getnamecallmethod = load_module("libraries/metatable/getnamecallmethod")
				
				local Metatable = {}
				
				function Metatable.isreadonly(table)
					Utils:Assert(typeof(table) == "table", "invalid argument #1 to 'isreadonly' (table expected, got " .. typeof(table) .. ")", 2)
				
				    local readonly, err = isreadonly(table)
				
					if err then
						error(err, 2)
					end
				
					return readonly
				end
				
				function Metatable.setreadonly(table, state)
					Utils:Assert(typeof(table) == "table", "invalid argument #1 to 'setreadonly' (table expected, got " .. typeof(table) .. ")", 2)
					Utils:Assert(typeof(state) == "boolean", "invalid argument #2 to 'setreadonly' (boolean expected, got " .. typeof(state) .. ")", 2)
				
				    local err = setreadonly(table, state)
				
					if err then
						error(err, 2)
					end
				end
				
				function Metatable.makereadonly(table)
					Utils:Assert(typeof(table) == "table", "invalid argument #1 to 'makereadonly' (table expected, got " .. typeof(table) .. ")", 2)
				
				    local err = setreadonly(table, true)
				
					if err then
						error(err, 2)
					end
				end
				
				function Metatable.makewritable(table)
					Utils:Assert(typeof(table) == "table", "invalid argument #1 to 'makewritable' (table expected, got " .. typeof(table) .. ")", 2)
				
				    local err = setreadonly(table, false)
				
					if err then
						error(err, 2)
					end
				end
				
				function Metatable.getrawmetatable(object)
				    local metatable, err = getrawmetatable(object)
				
					if err then
						error(err, 2)
					end
				
					return metatable
				end
				
				function Metatable.setrawmetatable(object, metatable)
					Utils:Assert(typeof(metatable) == "table", "invalid argument #2 to 'setrawmetatable' (table expected, got " .. typeof(metatable) .. ")", 2)
				
				    local object, err = setrawmetatable(object, metatable)
				
					if err then
						error(err, 2)
					end
				
					return object
				end
				
				function Metatable.getnamecallmethod()
				    local namecall, err = getnamecallmethod()
				
					if err then
						error(err, 2)
					end
				
					return namecall
				end
				
				return Metatable
			end,
			["isreadonly"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function isreadonly(table)
					local response, send_error = Bridge:SendAndReceive({
						["action"] = "isreadonly",
						["table"] = tostring(table):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.readonly
				end
				
				return isreadonly
			end,
			["setrawmetatable"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function setrawmetatable(object, metatable)
					local response, err = Bridge:SendAndReceive({
						["action"] = "setrawmetatable",
						["thread"] = tostring(coroutine.running()):split(" ")[2],
						["placeholder"] = tostring({ object, metatable }):split(" ")[2],
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return object
				end
				
				return setrawmetatable
			end,
			["setreadonly"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function setreadonly(table, state)
					local response, err = Bridge:SendAndReceive({
						["action"] = "setreadonly",
						["table"] = tostring(table):split(" ")[2],
						["state"] = state
					})
				
					if not response then
						return err
					end
				
					if not response.success then
						return response.message
					end
				end
				
				return setreadonly
			end,
		},
		["miscellaneous"] = {
			["init"] = function(load_module)
				local Context = load_module("core/context")
				local Utils = load_module("core/utils")
				
				local request = load_module("libraries/miscellaneous/request")
				local queue_on_teleport = load_module("libraries/miscellaneous/queue_on_teleport")
				
				local Miscellaneous = {}
				Miscellaneous.http = {}
				
				function Miscellaneous.request(options)
					Utils:Assert(typeof(options) == "table", "invalid argument #1 to 'request' (table expected, got " .. typeof(options) .. ") ", 2)
					Utils:Assert(typeof(options.Url) == "string", "invalid option 'Url' for argument #1 to 'request' (string expected, got " .. typeof(options.Url) .. ") ", 2)
					Utils:Assert(typeof(options.Method) == "string", "invalid option 'Method' for argument #1 to 'request' (string expected, got " .. typeof(options.Method) .. ") ", 2)
					
					if options.Header then
						Utils:Assert(typeof(options.Headers) == "table", "invalid option 'Headers' for argument #1 to 'request' (table expected, got " .. typeof(options.Headers) .. ") ", 2)
					end
				
					Utils:Assert(table.find({"GET", "POST", "PUT", "PATCH", "DELETE", "HEAD", "OPTIONS"}, options.Method), "invalid http method" .. options.Method .. "') ", 2)
				
					if table.find({"GET", "HEAD", "OPTIONS"}, options.Method) then
						Utils:Assert(not options.Body, "method '" .. options.Method .. "' does not allow a body", 2)
					end
				
					if table.find({"POST", "PUT", "PATCH"}, options.Method) then
						Utils:Assert(options.Body, "method '" .. options.Method .. "' requires a body", 2)
					end
				
					if options.Body then
						Utils:Assert(typeof(options.Body) == "string", "invalid option 'Body' for argument #1 to 'request' (string expected, got " .. typeof(options.Body) .. ") ", 2)
					end
				
					local response, err = request(options)
				
					if err then
						error(err, 2)
					end
				
					return response
				end
				
				function Miscellaneous.http.request(options)
					Utils:Assert(typeof(options) == "table", "invalid argument #1 to 'http.request' (table expected, got " .. typeof(options) .. ") ", 2)
					Utils:Assert(typeof(options.Url) == "string", "invalid option 'Url' for argument #1 to 'http.request' (string expected, got " .. typeof(options.Url) .. ") ", 2)
					Utils:Assert(typeof(options.Method) == "string", "invalid option 'Method' for argument #1 to 'http.request' (string expected, got " .. typeof(options.Method) .. ") ", 2)
					options.Headers = options.Headers or {}
					Utils:Assert(typeof(options.Headers) == "table", "invalid option 'Headers' for argument #1 to 'http.request' (table expected, got " .. typeof(options.Headers) .. ") ", 2)
				
					Utils:Assert(table.find({"GET", "POST", "PUT", "PATCH", "DELETE", "HEAD", "OPTIONS"}, options.Method), "invalid http method" .. options.Method .. "') ", 2)
				
					if table.find({"GET", "HEAD", "OPTIONS"}, options.Method) then
						Utils:Assert(not options.Body, "method '" .. options.Method .. "' does not allow a body", 2)
					end
				
					if table.find({"POST", "PUT", "PATCH"}, options.Method) then
						Utils:Assert(options.Body, "method '" .. options.Method .. "' requires a body", 2)
					end
				
					if options.Body then
						Utils:Assert(typeof(options.Body) == "string", "invalid option 'Body' for argument #1 to 'http.request' (string expected, got " .. typeof(options.Body) .. ") ", 2)
					end
				
					local response, err = request(options)
				
					if err then
						error(err, 2)
					end
				
					return response
				end
				
				function Miscellaneous.http_request(options)
					Utils:Assert(typeof(options) == "table", "invalid argument #1 to 'http_request' (table expected, got " .. typeof(options) .. ") ", 2)
					Utils:Assert(typeof(options.Url) == "string", "invalid option 'Url' for argument #1 to 'http_request' (string expected, got " .. typeof(options.Url) .. ") ", 2)
					Utils:Assert(typeof(options.Method) == "string", "invalid option 'Method' for argument #1 to 'http_request' (string expected, got " .. typeof(options.Method) .. ") ", 2)
					options.Headers = options.Headers or {}
					Utils:Assert(typeof(options.Headers) == "table", "invalid option 'Headers' for argument #1 to 'http_request' (table expected, got " .. typeof(options.Headers) .. ") ", 2)
				
					Utils:Assert(table.find({"GET", "POST", "PUT", "PATCH", "DELETE", "HEAD", "OPTIONS"}, options.Method), "invalid http method" .. options.Method .. "') ", 2)
				
					if table.find({"GET", "HEAD", "OPTIONS"}, options.Method) then
						Utils:Assert(not options.Body, "method '" .. options.Method .. "' does not allow a body", 2)
					end
				
					if table.find({"POST", "PUT", "PATCH"}, options.Method) then
						Utils:Assert(options.Body, "method '" .. options.Method .. "' requires a body", 2)
					end
				
					if options.Body then
						Utils:Assert(typeof(options.Body) == "string", "invalid option 'Body' for argument #1 to 'http_request' (string expected, got " .. typeof(options.Body) .. ") ", 2)
					end
				
					local response, err = request(options)
				
					if err then
						error(err, 2)
					end
				
					return response
				end
				
				function Miscellaneous.queue_on_teleport(source)
					Utils:Assert(typeof(source) == "string", "invalid argument #1 to 'queue_on_teleport' (string expected, got " .. typeof(source) .. ") ", 2)
				
					local err = queue_on_teleport(source)
				
					if err then
						error(err, 2)
					end
				end
				
				function Miscellaneous.queueonteleport(source)
					Utils:Assert(typeof(source) == "string", "invalid argument #1 to 'queueonteleport' (string expected, got " .. typeof(source) .. ") ", 2)
				
					local err = queue_on_teleport(source)
				
					if err then
						error(err, 2)
					end
				end
				
				function Miscellaneous.identifyexecutor()
					return Context.EXECUTOR_NAME, Context.EXECUTOR_VERSION
				end
				
				function Miscellaneous.getexecutorname()
					return Context.EXECUTOR_NAME
				end
				
				function Miscellaneous.getexecutorversion()
					return Context.EXECUTOR_VERSION
				end
				
				return Miscellaneous
			end,
			["queue_on_teleport"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function queue_on_teleport(source)
					local response, err = Bridge:SendAndReceive({
						["action"] = "queue_on_teleport",
						["placeholder"] = tostring({ source }):split(" ")[2]
					})
				
					if not response then
						return err
					end
				
					if not response.success then
						return response.message
					end
				end
				
				return queue_on_teleport
			end,
			["request"] = function(load_module)
				local HttpService = game:GetService("HttpService")
				
				local Bridge = load_module("core/bridge")
				local Context = load_module("core/context")
				local msgpack = load_module("third_party/msgpack")
				
				local function request(options)
					options.Headers = options.Headers or {}
					options.Headers["User-Agent"] = options.Headers["User-Agent"] or Context.USER_AGENT
					options.Headers["Exploit-Guid"] = tostring(Context.HWID)
					options.Headers[Context.EXECUTOR_NAME.."-Fingerprint"] = tostring(Context.HWID)
					options.Headers["Roblox-Place-Id"] = tostring(game.PlaceId)
					options.Headers["Roblox-Game-Id"] = tostring(game.JobId)
					options.Headers["Roblox-Session-Id"] = HttpService:JSONEncode({
						["GameId"] = tostring(game.JobId),
						["PlaceId"] = tostring(game.PlaceId)
					})
					
					if options.Cookies then
						local cookie = ""
				
						for name, value in pairs(options.Cookies) do
							cookie = cookie .. name .. "=" .. tostring(value) .. "; "
						end
				
						cookie = cookie:sub(1, -3)
						options.Headers["Cookie"] = cookie
					end
				
					local stream = Bridge:CreateStream()
				
					stream:Send({
						["action"] = "request",
						["url"] = options.Url,
						["method"] = options.Method,
						["headers"] = options.Headers,
						["body"] = options.Body
					})
				
					local response, err = stream:Receive()
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					local response_buffer = buffer.create(response.size)
				
					stream:Send({
						["response_buffer"] = tostring(response_buffer):split(" ")[2]
					})
					
					local response, err = stream:Receive()
				
					if not response then
						return nil, err
					end
				
					local response = msgpack.decode(buffer.tostring(response_buffer))
				
					return {
						Success = response.success,
						StatusCode = response.status_code,
						StatusMessage = response.status_message,
						Headers = response.headers,
						Body = response.body
					}
				end
				
				return request
			end,
		},
		["reflection"] = {
			["getfflag"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getfflag(fflag)
					local response, err = Bridge:SendAndReceive({
						["action"] = "getfflag",
						["fflag"] = fflag
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.value
				end
				
				return getfflag
			end,
			["getthreadidentity"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getthreadidentity()
					local response, err = Bridge:SendAndReceive({
						["action"] = "getthreadidentity",
						["thread"] = tostring(coroutine.running()):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.identity
				end
				
				return getthreadidentity
			end,
			["init"] = function(load_module)
				local Utils = load_module("core/utils")
				
				local getthreadidentity = load_module("libraries/reflection/getthreadidentity")
				local setthreadidentity = load_module("libraries/reflection/setthreadidentity")
				local isscriptable = load_module("libraries/reflection/isscriptable")
				local setscriptable = load_module("libraries/reflection/setscriptable")
				local getfflag = load_module("libraries/reflection/getfflag")
				local setfflag = load_module("libraries/reflection/setfflag")
				
				local Bridge = load_module("core/bridge")
				
				local Reflection = {}
				
				function Reflection.getthreadidentity()
					local identity, err = getthreadidentity()
				
					if err then
						error(err, 2)
					end
				
					return identity
				end
				
				
				function Reflection.getidentity()
					local identity, err = getthreadidentity()
				
					if err then
						error(err, 2)
					end
				
					return identity
				end
				
				function Reflection.getthreadcontext()
					local identity, err = getthreadidentity()
				
					if err then
						error(err, 2)
					end
				
					return identity
				end
				
				function Reflection.setthreadidentity(identity)
					Utils:Assert(typeof(identity) == "number", "invalid argument #1 to 'setthreadidentity' (number expected, got " .. typeof(identity) .. ") ", 2)
				
					local err = setthreadidentity(identity)
				
					if err then
						error(err, 2)
					end
				end
				
				function Reflection.setidentity(identity)
					Utils:Assert(typeof(identity) == "number", "invalid argument #1 to 'setidentity' (number expected, got " .. typeof(identity) .. ") ", 2)
				
					local err = setthreadidentity(identity)
				
					if err then
						error(err, 2)
					end
				end
				
				function Reflection.setthreadcontext(identity)
					Utils:Assert(typeof(identity) == "number", "invalid argument #1 to 'setthreadcontext' (number expected, got " .. typeof(identity) .. ") ", 2)
				
					local err = setthreadidentity(identity)
				
					if err then
						error(err, 2)
					end
				end
				
				function Reflection.isscriptable(object, property)
					Utils:Assert(typeof(object) == "Instance", "invalid argument #1 to 'isscriptable' (Instance expected, got " .. typeof(object) .. ") ", 2)
					Utils:Assert(typeof(property) == "string", "invalid argument #2 to 'isscriptable' (string expected, got " .. typeof(property) .. ") ", 2)
				
					local scriptable, err = isscriptable(object, property)
				
					if err then
						error(err, 2)
					end
				
					return scriptable
				end
				
				function Reflection.setscriptable(object, property, state)
					Utils:Assert(typeof(object) == "Instance", "invalid argument #1 to 'setscriptable' (Instance expected, got " .. typeof(object) .. ") ", 2)
					Utils:Assert(typeof(property) == "string", "invalid argument #2 to 'setscriptable' (string expected, got " .. typeof(property) .. ") ", 2)
					Utils:Assert(typeof(state) == "boolean", "invalid argument #3 to 'setscriptable' (boolean expected, got " .. typeof(state) .. ") ", 2)
				
					local scriptable, err = setscriptable(object, property, state)
				
					if err then
						error(err, 2)
					end
				
					return scriptable
				end
				
				function Reflection.getfflag(fflag)
					Utils:Assert(typeof(fflag) == "string", "invalid argument #1 to 'getfflag' (string expected, got " .. typeof(fflag) .. ") ", 2)
				
					local value, err = getfflag(fflag)
				
					if err then
						error(err, 2)
					end
				
					return value
				end
				
				function Reflection.setfflag(fflag, value)
					Utils:Assert(typeof(fflag) == "string", "invalid argument #1 to 'setfflag' (string expected, got " .. typeof(fflag) .. ") ", 2)
					Utils:Assert(typeof(value) == "string", "invalid argument #2 to 'setfflag' (string expected, got " .. typeof(value) .. ") ", 2)
				
					local err = setfflag(fflag, value)
				
					if err then
						error(err, 2)
					end
				end
				
				function Reflection.test(object)
					local placeholder = table.create(1)
					local response, err = Bridge:SendAndReceive({
						["action"] = "test",
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
				
					if not response then
						error(err, 2)
					end
				
					if not response.success then
						error(response.message, 2)
					end
				
					print(placeholder[1])
					print(typeof(placeholder[1]))
				
				end
				
				return Reflection
			end,
			["isscriptable"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function isscriptable(object, property)
					local response, err = Bridge:SendAndReceive({
						["action"] = "isscriptable",
						["placeholder"] = tostring({ object }):split(" ")[2],
						["property"] = property
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.scriptable
				end
				
				return isscriptable
			end,
			["setfflag"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function setfflag(fflag, value)
					local response, err = Bridge:SendAndReceive({
						["action"] = "setfflag",
						["fflag"] = fflag,
						["value"] = value
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				end
				
				return setfflag
			end,
			["setscriptable"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function setscriptable(object, property, state)
					local response, err = Bridge:SendAndReceive({
						["action"] = "setscriptable",
						["placeholder"] = tostring({ object }):split(" ")[2],
						["property"] = property,
						["state"] = state
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					return response.scriptable
				end
				
				return setscriptable
			end,
			["setthreadidentity"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function setthreadidentity(identity)
					identity = math.floor(identity)
				
					local response, send_error = Bridge:SendAndReceive({
						["action"] = "setthreadidentity",
						["identity"] = identity,
						["thread"] = tostring(coroutine.running()):split(" ")[2]
					})
				
					if not response then
						return err
					end
				
					if not response.success then
						return response.message
					end
				end
				
				return setthreadidentity
			end,
		},
		["script"] = {
			["getcallingscript"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local getscriptfromthread = load_module("libraries/script/getscriptfromthread")
				
				local function getcallingscript()
				    local calling_script, err = getscriptfromthread(coroutine.running())
				
				    if err then
				        return nil, err
				    end
				
					if calling_script == script then
						return nil
					end
				
					return calling_script
				end
				
				return getcallingscript
			end,
			["getloadedmodules"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getloadedmodules()
					local stream = Bridge:CreateStream()
				
					stream:Send({
						["action"] = "getloadedmodules",
						["thread"] = tostring(coroutine.running()):split(" ")[2]
					})
				
					local response, err = stream:Receive()
				
					if not response then
						Bridge:CloseStream(stream)
						return nil, err
					end
				
					if not response.success then
						Bridge:CloseStream(stream)
						return nil, response.message
					end
				
					if response.size == 0 then
						Bridge:CloseStream(stream)
						return {}
					end
				
					local placeholder = buffer.create(response.size)
				
					stream:Send({
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
					
					local success, err = stream:Wait()
				
					Bridge:CloseStream(stream)
				
					if not success then
						return nil, err
					end
				
					local loaded_modules = {}
					local module_paths = msgpack.decode(buffer.tostring(placeholder))
				
					for _, path in pairs(module_paths) do
						local module = Utils:FindFirstChildFromPath(path)
				
						table.insert(loaded_modules, module)
					end
					
					return loaded_modules
				end
				
				return getloadedmodules
			end,
			["getscriptbytecode"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				
				local function getscriptbytecode(script)
					local stream = Bridge:CreateStream()
				
					stream:Send({
						["action"] = "getscriptbytecode",
						["placeholder"] = tostring({ script }):split(" ")[2]
					})
				
					local response, err = stream:Receive()
				
					if not response then
						Bridge:CloseStream(stream)
						return nil, err
					end
				
					if not response.success then
						Bridge:CloseStream(stream)
						return nil, response.message
					end
				
					if response.size == 0 then
						Bridge:CloseStream(stream)
						return nil
					end
				
					local bytecode_buffer = buffer.create(response.size)
				
					stream:Send({
						["buffer"] = tostring(bytecode_buffer):split(" ")[2]
					})
				
					local success, err = stream:Wait()
				
					Bridge:CloseStream(stream)
				
					if not success then
						return nil, err
					end
				
					return buffer.tostring(bytecode_buffer)
				end
				
				return getscriptbytecode
			end,
			["getscriptclosure"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getscriptclosure(script)
					local replacement_module = Utils:GetRandomModule()
					local placeholder = { script, replacement_module }
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "getscriptclosure",
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
					if response.empty then
						return nil
					end
				
					local closure = debug.loadmodule(replacement_module)
					replacement_module:Destroy()
				
					return closure
				end
				
				return getscriptclosure
			end,
			["getscriptfromthread"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getscriptfromthread(thread)
					local placeholder = table.create(1)
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "getscriptfromthread",
						["current_thread"] = tostring(coroutine.running()):split(" ")[2],
						["target_thread"] = tostring(thread):split(" ")[2],
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
				    local thread_script = placeholder[1]
				
					if thread_script == script then
						return nil
					end
				
					return thread_script
				end
				
				return getscriptfromthread
			end,
			["getscripthash"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getscripthash(script)
					local response, err = Bridge:SendAndReceive({
						["action"] = "getscripthash",
						["placeholder"] = tostring({ script }):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
					    return nil, response.message
					end
				
					return response.hash
				end
				
				return getscripthash
			end,
			["getscripts"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local getgc = load_module("libraries/environment/getgc")
				
				local function getscripts()
					local gc, err = getgc()
				
				    if err then
				        return nil, err
				    end
				
					local scripts = {}
				
					for _, gco in gc do
						if typeof(gco) ~= "Instance" then continue end
				
						if gco:IsA("BaseScript") or gco.ClassName == "ModuleScript" then
							table.insert(scripts, gco)
						end
					end
				
					return scripts
				end

			end,
			["getsenv"] = function(load_module)
				local Bridge = load_module("core/bridge")
				
				local function getsenv(script)
					local placeholder = table.create(2)
					placeholder[1] = script
				
					local response, err = Bridge:SendAndReceive({
						["action"] = "getsenv",
						["placeholder"] = tostring(placeholder):split(" ")[2]
					})
				
					if not response then
						return nil, err
					end
				
					if not response.success then
						return nil, response.message
					end
				
				    local senv = placeholder[2]
				
					return senv
				end
			end,
			["init"] = function(load_module)
				
				local Utils = load_module("core/utils")
				
				local getcallingscript = load_module("libraries/script/getcallingscript")
				local getloadedmodules = load_module("libraries/script/getloadedmodules")
				local getscriptbytecode = load_module("libraries/script/getscriptbytecode")
				local getscriptclosure = load_module("libraries/script/getscriptclosure")
				local getscriptfromthread = load_module("libraries/script/getscriptfromthread")
				local getscripthash = load_module("libraries/script/getscripthash")
				local getscripts = load_module("libraries/script/getscripts")
				local getsenv = load_module("libraries/script/getsenv")
				
				local Script = {}
				
				function Script.getcallingscript()
					local calling_script, err = getcallingscript()
				
					if err then
						error(err, 2)
					end
				
					return calling_script
				end
				
				function Script.getscriptbytecode(script)
					Utils:Assert(typeof(script) == "Instance", "invalid argument #1 to 'getscriptbytecode' (BaseScript or ModuleScript expected, got " .. typeof(script) .. ") ", 2)
					Utils:Assert(script.ClassName == "LocalScript" or script.ClassName == "ModuleScript", "invalid argument #1 to 'getscriptbytecode' (LocalScript or ModuleScript expected, got " .. script.ClassName .. ") ", 2)
				
					local bytecode, err = getscriptbytecode(script)
				
					if err then
						error(err, 2)
					end
				
					return bytecode
				end
				
				function Script.dumpstring(script)
					Utils:Assert(typeof(script) == "Instance", "invalid argument #1 to 'dumpstring' (BaseScript or ModuleScript expected, got " .. typeof(script) .. ") ", 2)
					Utils:Assert(script.ClassName == "LocalScript" or script.ClassName == "ModuleScript", "invalid argument #1 to 'dumpstring' (LocalScript or ModuleScript expected, got " .. script.ClassName .. ") ", 2)
				
					local bytecode, err = getscriptbytecode(script)
				
					if err then
						error(err, 2)
					end
				
					return bytecode
				end
				
				function Script.getscripthash(script)
					Utils:Assert(typeof(script) == "Instance", "invalid argument #1 to 'getscripthash' (BaseScript or ModuleScript expected, got " .. typeof(script) .. ") ", 2)
					Utils:Assert(script.ClassName == "LocalScript" or script.ClassName == "ModuleScript", "invalid argument #1 to 'getscripthash' (LocalScript or ModuleScript expected, got " .. script.ClassName .. ") ", 2)
				
					local hash, err = getscripthash(script)
				
					if err then
						error(err, 2)
					end
				
					return hash
				end
				
				function Script.getscriptfromthread(thread)
					Utils:Assert(typeof(thread) == "thread", "invalid argument #1 to 'getscriptfromthread' (thread expected, got " .. typeof(thread) .. ") ", 2)
				
					local thread_script, err = getscriptfromthread(thread)
				
					if err then
						error(err, 2)
					end
				
					return thread_script
				end
				
				function Script.getsenv(script)
					Utils:Assert(typeof(script) == "Instance", "invalid argument #1 to 'getsenv' (BaseScript or ModuleScript expected, got " .. typeof(script) .. ") ", 2)
					Utils:Assert(script.ClassName == "LocalScript" or script.ClassName == "ModuleScript", "invalid argument #1 to 'getsenv' (LocalScript or ModuleScript expected, got " .. script.ClassName .. ") ", 2)
				
					local senv, err = getsenv(script)
				
					if err then
						error(err, 2)
					end
				
					return senv
				end
				
				function Script.getloadedmodules()
					local loaded_modules, err = getloadedmodules()
				
					if err then
						error(err, 2)
					end
				
					return loaded_modules
				end
				
				function Script.getscripts()
					local scripts, err = getscripts()
				
					if err then
						error(err, 2)
					end
				
					return scripts
				end
				
				function Script.getscriptclosure(script)
					Utils:Assert(typeof(script) == "Instance", "invalid argument #1 to 'getscriptclosure' (BaseScript or ModuleScript expected, got " .. typeof(script) .. ") ", 2)
					Utils:Assert(script.ClassName == "LocalScript" or script.ClassName == "ModuleScript", "invalid argument #1 to 'getscriptclosure' (LocalScript or ModuleScript expected, got " .. script.ClassName .. ") ", 2)
				
					local closure, err = getscriptclosure(script)
				
					if err then
						error(err, 2)
					end
				
					return closure
				end
				
				return Script
			end,
		},
	},
	["main"] = function(load_module)
		local loaded_modules = {}
		
		local function load_module(module_name)
			if loaded_modules[module_name] then
				return loaded_modules[module_name]
			end
		
			local nodes = module_name:split("/")
			local load = modules
		
			for _, node in nodes do
				load = load[node]
				if not load then
					error("failed to find module: " .. module_name, 2)
				end
			end
		
			local result
		
			if typeof(load) == "function" then
				result = load(load_module)
			elseif typeof(load) == "table" then
				local init = load.init
		
		        if typeof(init) == "function" then
		            result = init(load_module)
		        else
		            result = {}
		
		            for name, child in pairs(load) do
		                if name == "init" then continue end
		
						result[name] = load_module(module_name .. "/" .. name)
		            end
		        end
			else
				error("invalid module type (function or table expected, got "..typeof(load)..")", 2)
			end
		
			loaded_modules[module_name] = result
			return result
		end
		
		local function bootstrap()
			local Bridge = load_module("core/bridge")
			local Sandbox = load_module("core/sandbox")
			local ErrorHandler = load_module("core/error_handler")
		
			if not Bridge:Initialize() then
				return
			end
		
			Sandbox:Initialize()
			ErrorHandler:Initialize()
		end
		
		bootstrap()
	end,
	["third_party"] = {
		["drawinglib"] = function(load_module)
			local coreGui = game:GetService("CoreGui")
			
			local camera = workspace.CurrentCamera
			local drawingUI = Instance.new("ScreenGui")
			drawingUI.Name = "Drawing"
			drawingUI.IgnoreGuiInset = true
			drawingUI.DisplayOrder = 0x7fffffff
			drawingUI.Parent = coreGui
			
			local drawingIndex = 0
			local drawingFontsEnum = {
				[0] = Font.fromEnum(Enum.Font.Roboto),
				[1] = Font.fromEnum(Enum.Font.Legacy),
				[2] = Font.fromEnum(Enum.Font.SourceSans),
				[3] = Font.fromEnum(Enum.Font.RobotoMono)
			}
			
			local function getFontFromIndex(fontIndex)
				return drawingFontsEnum[fontIndex]
			end
			
			local function convertTransparency(transparency)
				return math.clamp(1 - transparency, 0, 1)
			end
			
			local baseDrawingObj = setmetatable({
				Visible = true,
				ZIndex = 0,
				Transparency = 1,
				Color = Color3.new(),
				Remove = function(self)
					setmetatable(self, nil)
				end,
				Destroy = function(self)
					setmetatable(self, nil)
				end,
				SetProperty = function(self, index, value)
					if self[index] ~= nil then
						self[index] = value
					else
						warn("Attempted to set invalid property: " .. tostring(index))
					end
				end,
				GetProperty = function(self, index)
					if self[index] ~= nil then
						return self[index]
					else
						warn("Attempted to get invalid property: " .. tostring(index))
						return nil
					end
				end,
				SetParent = function(self, parent)
					self.Parent = parent
				end
			}, {
				__add = function(t1, t2)
					local result = {}
					for index, value in pairs(t1) do
						result[index] = value
					end
					for index, value in pairs(t2) do
						result[index] = value
					end
					return result
				end
			})
			
			local DrawingLib = {}
			DrawingLib.Fonts = {
				["UI"] = 0,
				["System"] = 1,
				["Plex"] = 2,
				["Monospace"] = 3
			}
			
			function DrawingLib.new(drawingType)
				drawingIndex += 1
				if drawingType == "Line" then
					return DrawingLib.createLine()
				elseif drawingType == "Text" then
					return DrawingLib.createText()
				elseif drawingType == "Circle" then
					return DrawingLib.createCircle()
				elseif drawingType == "Square" then
					return DrawingLib.createSquare()
				elseif drawingType == "Image" then
					return DrawingLib.createImage()
				elseif drawingType == "Quad" then
					return DrawingLib.createQuad()
				elseif drawingType == "Triangle" then
					return DrawingLib.createTriangle()
				elseif drawingType == "Frame" then
					return DrawingLib.createFrame()
				elseif drawingType == "ScreenGui" then
					return DrawingLib.createScreenGui()
				elseif drawingType == "TextButton" then
					return DrawingLib.createTextButton()
				elseif drawingType == "TextLabel" then
					return DrawingLib.createTextLabel()
				elseif drawingType == "TextBox" then
					return DrawingLib.createTextBox()
				else
					error("Invalid drawing type: " .. tostring(drawingType))
				end
			end
			
			function DrawingLib.createLine()
				local lineObj = ({
					From = Vector2.zero,
					To = Vector2.zero,
					Thickness = 1
				} + baseDrawingObj)
			
				local lineFrame = Instance.new("Frame")
				lineFrame.Name = drawingIndex
				lineFrame.AnchorPoint = Vector2.new(0.5, 0.5)
				lineFrame.BorderSizePixel = 0
			
				lineFrame.Parent = drawingUI
				return setmetatable({Parent = drawingUI}, {
					__newindex = function(_, index, value)
						if lineObj[index] == nil then 
							warn("Invalid property: " .. tostring(index))
							return 
						end
			
						if index == "From" or index == "To" then
							local direction = (index == "From" and lineObj.To or value) - (index == "From" and value or lineObj.From)
							local center = (lineObj.To + lineObj.From) / 2
							local distance = direction.Magnitude
							local theta = math.deg(math.atan2(direction.Y, direction.X))
			
							lineFrame.Position = UDim2.fromOffset(center.X, center.Y)
							lineFrame.Rotation = theta
							lineFrame.Size = UDim2.fromOffset(distance, lineObj.Thickness)
						elseif index == "Thickness" then
							lineFrame.Size = UDim2.fromOffset((lineObj.To - lineObj.From).Magnitude, value)
						elseif index == "Visible" then
							lineFrame.Visible = value
						elseif index == "ZIndex" then
							lineFrame.ZIndex = value
						elseif index == "Transparency" then
							lineFrame.BackgroundTransparency = convertTransparency(value)
						elseif index == "Color" then
							lineFrame.BackgroundColor3 = value
						elseif index == "Parent" then
							lineFrame.Parent = value
						end
						lineObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								lineFrame:Destroy()
								lineObj:Remove()
							end
						end
						return lineObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			function DrawingLib.createText()
				local textObj = ({
					Text = "",
					Font = DrawingLib.Fonts.UI,
					Size = 0,
					Position = Vector2.zero,
					Center = false,
					Outline = false,
					OutlineColor = Color3.new()
				} + baseDrawingObj)
			
				local textLabel, uiStroke = Instance.new("TextLabel"), Instance.new("UIStroke")
				textLabel.Name = drawingIndex
				textLabel.AnchorPoint = Vector2.new(0.5, 0.5)
				textLabel.BorderSizePixel = 0
				textLabel.BackgroundTransparency = 1
			
				local function updateTextPosition()
					local textBounds = textLabel.TextBounds
					local offset = textBounds / 2
					textLabel.Size = UDim2.fromOffset(textBounds.X, textBounds.Y)
					textLabel.Position = UDim2.fromOffset(textObj.Position.X + (not textObj.Center and offset.X or 0), textObj.Position.Y + offset.Y)
				end
			
				textLabel:GetPropertyChangedSignal("TextBounds"):Connect(updateTextPosition)
			
				uiStroke.Thickness = 1
				uiStroke.Enabled = textObj.Outline
				uiStroke.Color = textObj.Color
			
				textLabel.Parent, uiStroke.Parent = drawingUI, textLabel
			
				return setmetatable({Parent = drawingUI}, {
					__newindex = function(_, index, value)
						if textObj[index] == nil then 
							warn("Invalid property: " .. tostring(index))
							return 
						end
			
						if index == "Text" then
							textLabel.Text = value
						elseif index == "Font" then
							textLabel.FontFace = getFontFromIndex(math.clamp(value, 0, 3))
						elseif index == "Size" then
							textLabel.TextSize = value
						elseif index == "Position" then
							updateTextPosition()
						elseif index == "Center" then
							textLabel.Position = UDim2.fromOffset((value and camera.ViewportSize / 2 or textObj.Position).X, textObj.Position.Y)
						elseif index == "Outline" then
							uiStroke.Enabled = value
						elseif index == "OutlineColor" then
							uiStroke.Color = value
						elseif index == "Visible" then
							textLabel.Visible = value
						elseif index == "ZIndex" then
							textLabel.ZIndex = value
						elseif index == "Transparency" then
							local transparency = convertTransparency(value)
							textLabel.TextTransparency = transparency
							uiStroke.Transparency = transparency
						elseif index == "Color" then
							textLabel.TextColor3 = value
						elseif index == "Parent" then
							textLabel.Parent = value
						end
						textObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								textLabel:Destroy()
								textObj:Remove()
							end
						elseif index == "TextBounds" then
							return textLabel.TextBounds
						end
						return textObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			function DrawingLib.createCircle()
				local circleObj = ({
					Radius = 150,
					Position = Vector2.zero,
					Thickness = 0.7,
					Filled = false
				} + baseDrawingObj)
			
				local circleFrame, uiCorner, uiStroke = Instance.new("Frame"), Instance.new("UICorner"), Instance.new("UIStroke")
				circleFrame.Name = drawingIndex
				circleFrame.AnchorPoint = Vector2.new(0.5, 0.5)
				circleFrame.BorderSizePixel = 0
			
				uiCorner.CornerRadius = UDim.new(1, 0)
				circleFrame.Size = UDim2.fromOffset(circleObj.Radius, circleObj.Radius)
				uiStroke.Thickness = circleObj.Thickness
				uiStroke.ApplyStrokeMode = Enum.ApplyStrokeMode.Border
			
				circleFrame.Parent, uiCorner.Parent, uiStroke.Parent = drawingUI, circleFrame, circleFrame
			
				return setmetatable({Parent = drawingUI}, {
					__newindex = function(_, index, value)
						if circleObj[index] == nil then 
							warn("Invalid property: " .. tostring(index))
							return 
						end
			
						if index == "Radius" then
							local radius = value * 2
							circleFrame.Size = UDim2.fromOffset(radius, radius)
						elseif index == "Position" then
							circleFrame.Position = UDim2.fromOffset(value.X, value.Y)
						elseif index == "Thickness" then
							uiStroke.Thickness = math.clamp(value, 0.6, 0x7fffffff)
						elseif index == "Filled" then
							circleFrame.BackgroundTransparency = value and convertTransparency(circleObj.Transparency) or 1
							uiStroke.Enabled = not value
						elseif index == "Visible" then
							circleFrame.Visible = value
						elseif index == "ZIndex" then
							circleFrame.ZIndex = value
						elseif index == "Transparency" then
							local transparency = convertTransparency(value)
							circleFrame.BackgroundTransparency = circleObj.Filled and transparency or 1
							uiStroke.Transparency = transparency
						elseif index == "Color" then
							circleFrame.BackgroundColor3 = value
							uiStroke.Color = value
						elseif index == "Parent" then
							circleFrame.Parent = value
						end
						circleObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								circleFrame:Destroy()
								circleObj:Remove()
							end
						end
						return circleObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			function DrawingLib.createSquare()
				local squareObj = ({
					Size = Vector2.zero,
					Position = Vector2.zero,
					Thickness = 0.7,
					Filled = false
				} + baseDrawingObj)
			
				local squareFrame, uiStroke = Instance.new("Frame"), Instance.new("UIStroke")
				squareFrame.Name = drawingIndex
				squareFrame.BorderSizePixel = 0
			
				squareFrame.Parent, uiStroke.Parent = drawingUI, squareFrame
			
				return setmetatable({Parent = drawingUI}, {
					__newindex = function(_, index, value)
						if squareObj[index] == nil then 
							warn("Invalid property: " .. tostring(index))
							return 
						end
			
						if index == "Size" then
							squareFrame.Size = UDim2.fromOffset(value.X, value.Y)
						elseif index == "Position" then
							squareFrame.Position = UDim2.fromOffset(value.X, value.Y)
						elseif index == "Thickness" then
							uiStroke.Thickness = math.clamp(value, 0.6, 0x7fffffff)
						elseif index == "Filled" then
							squareFrame.BackgroundTransparency = value and convertTransparency(squareObj.Transparency) or 1
							uiStroke.Enabled = not value
						elseif index == "Visible" then
							squareFrame.Visible = value
						elseif index == "ZIndex" then
							squareFrame.ZIndex = value
						elseif index == "Transparency" then
							local transparency = convertTransparency(value)
							squareFrame.BackgroundTransparency = squareObj.Filled and transparency or 1
							uiStroke.Transparency = transparency
						elseif index == "Color" then
							squareFrame.BackgroundColor3 = value
							uiStroke.Color = value
						elseif index == "Parent" then
							squareFrame.Parent = value
						end
						squareObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								squareFrame:Destroy()
								squareObj:Remove()
							end
						end
						return squareObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			function DrawingLib.createImage()
				local imageObj = ({
					Data = "",
					DataURL = "rbxassetid://0",
					Size = Vector2.zero,
					Position = Vector2.zero
				} + baseDrawingObj)
			
				local imageFrame = Instance.new("ImageLabel")
				imageFrame.Name = drawingIndex
				imageFrame.BorderSizePixel = 0
				imageFrame.ScaleType = Enum.ScaleType.Stretch
				imageFrame.BackgroundTransparency = 1
			
				imageFrame.Parent = drawingUI
			
				return setmetatable({Parent = drawingUI}, {
					__newindex = function(_, index, value)
						if imageObj[index] == nil then 
							warn("Invalid property: " .. tostring(index))
							return 
						end
			
						if index == "Data" then
						elseif index == "DataURL" then
							imageFrame.Image = value
						elseif index == "Size" then
							imageFrame.Size = UDim2.fromOffset(value.X, value.Y)
						elseif index == "Position" then
							imageFrame.Position = UDim2.fromOffset(value.X, value.Y)
						elseif index == "Visible" then
							imageFrame.Visible = value
						elseif index == "ZIndex" then
							imageFrame.ZIndex = value
						elseif index == "Transparency" then
							imageFrame.ImageTransparency = convertTransparency(value)
						elseif index == "Color" then
							imageFrame.ImageColor3 = value
						elseif index == "Parent" then
							imageFrame.Parent = value
						end
						imageObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								imageFrame:Destroy()
								imageObj:Remove()
							end
						elseif index == "Data" then
							return nil 
						end
						return imageObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			function DrawingLib.createQuad()
				local quadObj = ({
					PointA = Vector2.zero,
					PointB = Vector2.zero,
					PointC = Vector2.zero,
					PointD = Vector2.zero,
					Thickness = 1,
					Filled = false
				} + baseDrawingObj)
			
				local _linePoints = {
					A = DrawingLib.createLine(),
					B = DrawingLib.createLine(),
					C = DrawingLib.createLine(),
					D = DrawingLib.createLine()
				}
			
				local fillFrame = Instance.new("Frame")
				fillFrame.Name = drawingIndex .. "_Fill"
				fillFrame.BorderSizePixel = 0
				fillFrame.BackgroundTransparency = quadObj.Transparency
				fillFrame.BackgroundColor3 = quadObj.Color
				fillFrame.ZIndex = quadObj.ZIndex
				fillFrame.Visible = quadObj.Visible and quadObj.Filled
			
				fillFrame.Parent = drawingUI
			
				return setmetatable({Parent = drawingUI}, {
					__newindex = function(_, index, value)
						if quadObj[index] == nil then 
							warn("Invalid property: " .. tostring(index))
							return 
						end
			
						if index == "PointA" then
							_linePoints.A.From = value
							_linePoints.B.To = value
						elseif index == "PointB" then
							_linePoints.B.From = value
							_linePoints.C.To = value
						elseif index == "PointC" then
							_linePoints.C.From = value
							_linePoints.D.To = value
						elseif index == "PointD" then
							_linePoints.D.From = value
							_linePoints.A.To = value
						elseif index == "Thickness" or index == "Visible" or index == "Color" or index == "ZIndex" then
							for _, linePoint in pairs(_linePoints) do
								linePoint[index] = value
							end
							if index == "Visible" then
								fillFrame.Visible = value and quadObj.Filled
							elseif index == "Color" then
								fillFrame.BackgroundColor3 = value
							elseif index == "ZIndex" then
								fillFrame.ZIndex = value
							end
						elseif index == "Filled" then
							for _, linePoint in pairs(_linePoints) do
								linePoint.Transparency = value and 1 or quadObj.Transparency
							end
							fillFrame.Visible = value
						elseif index == "Parent" then
							fillFrame.Parent = value
						end
						quadObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								for _, linePoint in pairs(_linePoints) do
									linePoint:Remove()
								end
								fillFrame:Destroy()
								quadObj:Remove()
							end
						end
						return quadObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			function DrawingLib.createTriangle()
				local triangleObj = ({
					PointA = Vector2.zero,
					PointB = Vector2.zero,
					PointC = Vector2.zero,
					Thickness = 1,
					Filled = false
				} + baseDrawingObj)
			
				local _linePoints = {
					A = DrawingLib.createLine(),
					B = DrawingLib.createLine(),
					C = DrawingLib.createLine()
				}
			
				local fillFrame = Instance.new("Frame")
				fillFrame.Name = drawingIndex .. "_Fill"
				fillFrame.BorderSizePixel = 0
				fillFrame.BackgroundTransparency = triangleObj.Transparency
				fillFrame.BackgroundColor3 = triangleObj.Color
				fillFrame.ZIndex = triangleObj.ZIndex
				fillFrame.Visible = triangleObj.Visible and triangleObj.Filled
			
				fillFrame.Parent = drawingUI
			
				return setmetatable({Parent = drawingUI}, {
					__newindex = function(_, index, value)
						if triangleObj[index] == nil then 
							warn("Invalid property: " .. tostring(index))
							return 
						end
			
						if index == "PointA" then
							_linePoints.A.From = value
							_linePoints.B.To = value
						elseif index == "PointB" then
							_linePoints.B.From = value
							_linePoints.C.To = value
						elseif index == "PointC" then
							_linePoints.C.From = value
							_linePoints.A.To = value
						elseif index == "Thickness" or index == "Visible" or index == "Color" or index == "ZIndex" then
							for _, linePoint in pairs(_linePoints) do
								linePoint[index] = value
							end
							if index == "Visible" then
								fillFrame.Visible = value and triangleObj.Filled
							elseif index == "Color" then
								fillFrame.BackgroundColor3 = value
							elseif index == "ZIndex" then
								fillFrame.ZIndex = value
							end
						elseif index == "Filled" then
							for _, linePoint in pairs(_linePoints) do
								linePoint.Transparency = value and 1 or triangleObj.Transparency
							end
							fillFrame.Visible = value
						elseif index == "Parent" then
							fillFrame.Parent = value
						end
						triangleObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								for _, linePoint in pairs(_linePoints) do
									linePoint:Remove()
								end
								fillFrame:Destroy()
								triangleObj:Remove()
							end
						end
						return triangleObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			function DrawingLib.createFrame()
				local frameObj = ({
					Size = UDim2.new(0, 100, 0, 100),
					Position = UDim2.new(0, 0, 0, 0),
					Color = Color3.new(1, 1, 1),
					Transparency = 0,
					Visible = true,
					ZIndex = 1
				} + baseDrawingObj)
			
				local frame = Instance.new("Frame")
				frame.Name = drawingIndex
				frame.Size = frameObj.Size
				frame.Position = frameObj.Position
				frame.BackgroundColor3 = frameObj.Color
				frame.BackgroundTransparency = convertTransparency(frameObj.Transparency)
				frame.Visible = frameObj.Visible
				frame.ZIndex = frameObj.ZIndex
				frame.BorderSizePixel = 0
			
				frame.Parent = drawingUI
			
				return setmetatable({Parent = drawingUI}, {
					__newindex = function(_, index, value)
						if frameObj[index] == nil then
							warn("Invalid property: " .. tostring(index))
							return
						end
			
						if index == "Size" then
							frame.Size = value
						elseif index == "Position" then
							frame.Position = value
						elseif index == "Color" then
							frame.BackgroundColor3 = value
						elseif index == "Transparency" then
							frame.BackgroundTransparency = convertTransparency(value)
						elseif index == "Visible" then
							frame.Visible = value
						elseif index == "ZIndex" then
							frame.ZIndex = value
						elseif index == "Parent" then
							frame.Parent = value
						end
						frameObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								frame:Destroy()
								frameObj:Remove()
							end
						end
						return frameObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			function DrawingLib.createScreenGui()
				local screenGuiObj = ({
					IgnoreGuiInset = true,
					DisplayOrder = 0,
					ResetOnSpawn = true,
					ZIndexBehavior = Enum.ZIndexBehavior.Sibling,
					Enabled = true
				} + baseDrawingObj)
			
				local screenGui = Instance.new("ScreenGui")
				screenGui.Name = drawingIndex
				screenGui.IgnoreGuiInset = screenGuiObj.IgnoreGuiInset
				screenGui.DisplayOrder = screenGuiObj.DisplayOrder
				screenGui.ResetOnSpawn = screenGuiObj.ResetOnSpawn
				screenGui.ZIndexBehavior = screenGuiObj.ZIndexBehavior
				screenGui.Enabled = screenGuiObj.Enabled
			
				screenGui.Parent = coreGui
			
				return setmetatable({Parent = coreGui}, {
					__newindex = function(_, index, value)
						if screenGuiObj[index] == nil then
							warn("Invalid property: " .. tostring(index))
							return
						end
			
						if index == "IgnoreGuiInset" then
							screenGui.IgnoreGuiInset = value
						elseif index == "DisplayOrder" then
							screenGui.DisplayOrder = value
						elseif index == "ResetOnSpawn" then
							screenGui.ResetOnSpawn = value
						elseif index == "ZIndexBehavior" then
							screenGui.ZIndexBehavior = value
						elseif index == "Enabled" then
							screenGui.Enabled = value
						elseif index == "Parent" then
							screenGui.Parent = value
						end
						screenGuiObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								screenGui:Destroy()
								screenGuiObj:Remove()
							end
						end
						return screenGuiObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			
			
			function DrawingLib.createTextButton()
				local buttonObj = ({
					Text = "Button",
					Font = DrawingLib.Fonts.UI,
					Size = 20,
					Position = UDim2.new(0, 0, 0, 0),
					Color = Color3.new(1, 1, 1),
					BackgroundColor = Color3.new(0.2, 0.2, 0.2),
					Transparency = 0,
					Visible = true,
					ZIndex = 1,
					MouseButton1Click = nil
				} + baseDrawingObj)
			
				local button = Instance.new("TextButton")
				button.Name = drawingIndex
				button.Text = buttonObj.Text
				button.FontFace = getFontFromIndex(buttonObj.Font)
				button.TextSize = buttonObj.Size
				button.Position = buttonObj.Position
				button.TextColor3 = buttonObj.Color
				button.BackgroundColor3 = buttonObj.BackgroundColor
				button.BackgroundTransparency = convertTransparency(buttonObj.Transparency)
				button.Visible = buttonObj.Visible
				button.ZIndex = buttonObj.ZIndex
			
				button.Parent = drawingUI
			
				local buttonEvents = {}
			
				return setmetatable({
					Parent = drawingUI,
					Connect = function(_, eventName, callback)
						if eventName == "MouseButton1Click" then
							if buttonEvents["MouseButton1Click"] then
								buttonEvents["MouseButton1Click"]:Disconnect()
							end
							buttonEvents["MouseButton1Click"] = button.MouseButton1Click:Connect(callback)
						else
							warn("Invalid event: " .. tostring(eventName))
						end
					end
				}, {
					__newindex = function(_, index, value)
						if buttonObj[index] == nil then
							warn("Invalid property: " .. tostring(index))
							return
						end
			
						if index == "Text" then
							button.Text = value
						elseif index == "Font" then
							button.FontFace = getFontFromIndex(math.clamp(value, 0, 3))
						elseif index == "Size" then
							button.TextSize = value
						elseif index == "Position" then
							button.Position = value
						elseif index == "Color" then
							button.TextColor3 = value
						elseif index == "BackgroundColor" then
							button.BackgroundColor3 = value
						elseif index == "Transparency" then
							button.BackgroundTransparency = convertTransparency(value)
						elseif index == "Visible" then
							button.Visible = value
						elseif index == "ZIndex" then
							button.ZIndex = value
						elseif index == "Parent" then
							button.Parent = value
						elseif index == "MouseButton1Click" then
							if typeof(value) == "function" then
								if buttonEvents["MouseButton1Click"] then
									buttonEvents["MouseButton1Click"]:Disconnect()
								end
								buttonEvents["MouseButton1Click"] = button.MouseButton1Click:Connect(value)
							else
								warn("Invalid value for MouseButton1Click: expected function, got " .. typeof(value))
							end
						end
						buttonObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								button:Destroy()
								buttonObj:Remove()
							end
						end
						return buttonObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			function DrawingLib.createTextLabel()
				local labelObj = ({
					Text = "Label",
					Font = DrawingLib.Fonts.UI,
					Size = 20,
					Position = UDim2.new(0, 0, 0, 0),
					Color = Color3.new(1, 1, 1),
					BackgroundColor = Color3.new(0.2, 0.2, 0.2),
					Transparency = 0,
					Visible = true,
					ZIndex = 1
				} + baseDrawingObj)
			
				local label = Instance.new("TextLabel")
				label.Name = drawingIndex
				label.Text = labelObj.Text
				label.FontFace = getFontFromIndex(labelObj.Font)
				label.TextSize = labelObj.Size
				label.Position = labelObj.Position
				label.TextColor3 = labelObj.Color
				label.BackgroundColor3 = labelObj.BackgroundColor
				label.BackgroundTransparency = convertTransparency(labelObj.Transparency)
				label.Visible = labelObj.Visible
				label.ZIndex = labelObj.ZIndex
			
				label.Parent = drawingUI
			
				return setmetatable({Parent = drawingUI}, {
					__newindex = function(_, index, value)
						if labelObj[index] == nil then
							warn("Invalid property: " .. tostring(index))
							return
						end
			
						if index == "Text" then
							label.Text = value
						elseif index == "Font" then
							label.FontFace = getFontFromIndex(math.clamp(value, 0, 3))
						elseif index == "Size" then
							label.TextSize = value
						elseif index == "Position" then
							label.Position = value
						elseif index == "Color" then
							label.TextColor3 = value
						elseif index == "BackgroundColor" then
							label.BackgroundColor3 = value
						elseif index == "Transparency" then
							label.BackgroundTransparency = convertTransparency(value)
						elseif index == "Visible" then
							label.Visible = value
						elseif index == "ZIndex" then
							label.ZIndex = value
						elseif index == "Parent" then
							label.Parent = value
						end
						labelObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								label:Destroy()
								labelObj:Remove()
							end
						end
						return labelObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			function DrawingLib.createTextBox()
				local boxObj = ({
					Text = "",
					Font = DrawingLib.Fonts.UI,
					Size = 20,
					Position = UDim2.new(0, 0, 0, 0),
					Color = Color3.new(1, 1, 1),
					BackgroundColor = Color3.new(0.2, 0.2, 0.2),
					Transparency = 0,
					Visible = true,
					ZIndex = 1
				} + baseDrawingObj)
			
				local textBox = Instance.new("TextBox")
				textBox.Name = drawingIndex
				textBox.Text = boxObj.Text
				textBox.FontFace = getFontFromIndex(boxObj.Font)
				textBox.TextSize = boxObj.Size
				textBox.Position = boxObj.Position
				textBox.TextColor3 = boxObj.Color
				textBox.BackgroundColor3 = boxObj.BackgroundColor
				textBox.BackgroundTransparency = convertTransparency(boxObj.Transparency)
				textBox.Visible = boxObj.Visible
				textBox.ZIndex = boxObj.ZIndex
			
				textBox.Parent = drawingUI
			
				return setmetatable({Parent = drawingUI}, {
					__newindex = function(_, index, value)
						if boxObj[index] == nil then
							warn("Invalid property: " .. tostring(index))
							return
						end
			
						if index == "Text" then
							textBox.Text = value
						elseif index == "Font" then
							textBox.FontFace = getFontFromIndex(math.clamp(value, 0, 3))
						elseif index == "Size" then
							textBox.TextSize = value
						elseif index == "Position" then
							textBox.Position = value
						elseif index == "Color" then
							textBox.TextColor3 = value
						elseif index == "BackgroundColor" then
							textBox.BackgroundColor3 = value
						elseif index == "Transparency" then
							textBox.BackgroundTransparency = convertTransparency(value)
						elseif index == "Visible" then
							textBox.Visible = value
						elseif index == "ZIndex" then
							textBox.ZIndex = value
						elseif index == "Parent" then
							textBox.Parent = value
						end
						boxObj[index] = value
					end,
					__index = function(self, index)
						if index == "Remove" or index == "Destroy" then
							return function()
								textBox:Destroy()
								boxObj:Remove()
							end
						end
						return boxObj[index]
					end,
					__tostring = function() return "Drawing" end
				})
			end
			
			local drawingFunctions = {}
			
			function drawingFunctions.isrenderobj(drawingObj)
				local success, isrenderobj = pcall(function()
					return drawingObj.Parent == drawingUI
				end)
				if not success then return false end
				return isrenderobj
			end
			
			function drawingFunctions.getrenderproperty(drawingObj, property)
				local success, drawingProperty  = pcall(function()
					return drawingObj[property]
				end)
				if not success then return end
			
				if drawingProperty ~= nil then
					return drawingProperty
				end
			end
			
			function drawingFunctions.setrenderproperty(drawingObj, property, value)
				assert(drawingFunctions.getrenderproperty(drawingObj, property), "'" .. tostring(property) .. "' is not a valid property of " .. tostring(drawingObj) .. ", " .. tostring(typeof(drawingObj)))
				drawingObj[property]  = value
			end
			
			function drawingFunctions.cleardrawcache()
				for _, drawing in drawingUI:GetDescendants() do
					drawing:Remove()
				end
			end
			
			return {Drawing = DrawingLib, functions = drawingFunctions}

		end,
		["lz4"] = function(load_module)
			--!strict
			-- metatablecat 2022
			-- credits: https://devforum.roblox.com/t/lower-database-storage-by-400/2975398
			
			local lz4 = {}
			
			type Streamer = {
				Offset: number,
				Source: string,
				Length: number,
				IsFinished: boolean,
				LastUnreadBytes: number,
			
				read: (Streamer, len: number?, shiftOffset: boolean?) -> string,
				seek: (Streamer, len: number) -> (),
				append: (Streamer, newData: string) -> (),
				toEnd: (Streamer) -> ()
			}
			
			type BlockData = {
				[number]: {
					Literal: string,
					LiteralLength: number,
					MatchOffset: number?,
					MatchLength: number?
				}
			}
			
			local function plainFind(str, pat)
				return string.find(str, pat, 0, true)
			end
			
			local function streamer(str): Streamer
				local Stream = {}
				Stream.Offset = 0
				Stream.Source = str
				Stream.Length = string.len(str)
				Stream.IsFinished = false	
				Stream.LastUnreadBytes = 0
			
				function Stream.read(self: Streamer, len: number?, shift: boolean?): string
					local len = len or 1
					local shift = if shift ~= nil then shift else true
					local dat = string.sub(self.Source, self.Offset + 1, self.Offset + len)
			
					local dataLength = string.len(dat)
					local unreadBytes = len - dataLength
			
					if shift then
						self:seek(len)
					end
			
					self.LastUnreadBytes = unreadBytes
					return dat
				end
			
				function Stream.seek(self: Streamer, len: number)
					local len = len or 1
			
					self.Offset = math.clamp(self.Offset + len, 0, self.Length)
					self.IsFinished = self.Offset >= self.Length
				end
			
				function Stream.append(self: Streamer, newData: string)
					-- adds new data to the end of a stream
					self.Source ..= newData
					self.Length = string.len(self.Source)
					self:seek(0) --hacky but forces a recalculation of the isFinished flag
				end
			
				function Stream.toEnd(self: Streamer)
					self:seek(self.Length)
				end
			
				return Stream
			end
			
			function lz4.compress(str: string): string
				local blocks: BlockData = {}
				local iostream = streamer(str)
			
				if iostream.Length > 12 then
					local firstFour = iostream:read(4)
			
					local processed = firstFour
					local lit = firstFour
					local match = ""
					local LiteralPushValue = ""
					local pushToLiteral = true
			
					repeat
						pushToLiteral = true
						local nextByte = iostream:read()
			
						if plainFind(processed, nextByte) then
							local next3 = iostream:read(3, false)
			
							if string.len(next3) < 3 then
								--push bytes to literal block then break
								LiteralPushValue = nextByte .. next3
								iostream:seek(3)
							else
								match = nextByte .. next3
			
								local matchPos = plainFind(processed, match)
								if matchPos then
									iostream:seek(3)
									repeat
										local nextMatchByte = iostream:read(1, false)
										local newResult = match .. nextMatchByte
			
										local repos = plainFind(processed, newResult) 
										if repos then
											match = newResult
											matchPos = repos
											iostream:seek(1)
										end
									until not plainFind(processed, newResult) or iostream.IsFinished
			
									local matchLen = string.len(match)
									local pushMatch = true
			
									if iostream.Length - iostream.Offset <= 5 then
										LiteralPushValue = match
										pushMatch = false
										--better safe here, dont bother pushing to match ever
									end
			
									if pushMatch then
										pushToLiteral = false
			
										-- gets the position from the end of processed, then slaps it onto processed
										local realPosition = string.len(processed) - matchPos
										processed = processed .. match
			
										table.insert(blocks, {
											Literal = lit,
											LiteralLength = string.len(lit),
											MatchOffset = realPosition + 1,
											MatchLength = matchLen,
										})
										lit = ""
									end
								else
									LiteralPushValue = nextByte
								end
							end
						else
							LiteralPushValue = nextByte
						end
			
						if pushToLiteral then
							lit = lit .. LiteralPushValue
							processed = processed .. nextByte
						end
					until iostream.IsFinished
					table.insert(blocks, {
						Literal = lit,
						LiteralLength = string.len(lit)
					})
				else
					local str = iostream.Source
					blocks[1] = {
						Literal = str,
						LiteralLength = string.len(str)
					}
				end
			
				-- generate the output chunk
				-- %s is for adding header
				local output = string.rep("\x00", 4)
				local function write(char)
					output = output .. char
				end
				-- begin working through chunks
				for chunkNum, chunk in blocks do
					local litLen = chunk.LiteralLength
					local matLen = (chunk.MatchLength or 4) - 4
			
					-- create token
					local tokenLit = math.clamp(litLen, 0, 15)
					local tokenMat = math.clamp(matLen, 0, 15)
			
					local token = bit32.lshift(tokenLit, 4) + tokenMat
					write(string.pack("<I1", token))
			
					if litLen >= 15 then
						litLen = litLen - 15
						--begin packing extra bytes
						repeat
							local nextToken = math.clamp(litLen, 0, 0xFF)
							write(string.pack("<I1", nextToken))
							if nextToken == 0xFF then
								litLen = litLen - 255
							end
						until nextToken < 0xFF
					end
			
					-- push raw lit data
					write(chunk.Literal)
			
					if chunkNum ~= #blocks then
						-- push offset as u16
						write(string.pack("<I2", chunk.MatchOffset))
			
						-- pack extra match bytes
						if matLen >= 15 then
							matLen = matLen - 15
			
							repeat
								local nextToken = math.clamp(matLen, 0, 0xFF)
								write(string.pack("<I1", nextToken))
								if nextToken == 0xFF then
									matLen = matLen - 255
								end
							until nextToken < 0xFF
						end
					end
				end
				--append chunks
				local compLen = string.len(output) - 4
				local decompLen = iostream.Length
			
				return string.pack("<I4", compLen) .. string.pack("<I4", decompLen) .. output
			end
			
			function lz4.decompress(lz4data: string): string
				local inputStream = streamer(lz4data)
			
				local compressedLen = string.unpack("<I4", inputStream:read(4))
				local decompressedLen = string.unpack("<I4", inputStream:read(4))
				local reserved = string.unpack("<I4", inputStream:read(4))
			
				if compressedLen == 0 then
					return inputStream:read(decompressedLen)
				end
			
				local outputStream = streamer("")
			
				repeat
					local token = string.byte(inputStream:read())
					local litLen = bit32.rshift(token, 4)
					local matLen = bit32.band(token, 15) + 4
			
					if litLen >= 15 then
						repeat
							local nextByte = string.byte(inputStream:read())
							litLen += nextByte
						until nextByte ~= 0xFF
					end
			
					local literal = inputStream:read(litLen)
					outputStream:append(literal)
					outputStream:toEnd()
					if outputStream.Length < decompressedLen then
						--match
						local offset = string.unpack("<I2", inputStream:read(2))
						if matLen >= 19 then
							repeat
								local nextByte = string.byte(inputStream:read())
								matLen += nextByte
							until nextByte ~= 0xFF
						end
			
						outputStream:seek(-offset)
						local pos = outputStream.Offset
						local match = outputStream:read(matLen)
						local unreadBytes = outputStream.LastUnreadBytes
						local extra
						if unreadBytes then
							repeat
								outputStream.Offset = pos
								extra = outputStream:read(unreadBytes)
								unreadBytes = outputStream.LastUnreadBytes
								match ..= extra
							until unreadBytes <= 0
						end
			
						outputStream:append(match)
						outputStream:toEnd()
					end
			
				until outputStream.Length >= decompressedLen
			
				return outputStream.Source
			end
			
			return lz4

		end,
		["msgpack"] = function(load_module)
			--!native
			--!strict
			local msgpack = {}
			
			local band = bit32.band
			local bor = bit32.bor
			local bufferCreate = buffer.create
			local bufferLen = buffer.len
			local bufferCopy = buffer.copy
			local readstring = buffer.readstring
			local writestring = buffer.writestring
			local readu8 = buffer.readu8
			local readi8 = buffer.readi8
			local writeu8 = buffer.writeu8
			local writei8 = buffer.writei8
			local lshift = bit32.lshift
			local extract = bit32.extract
			local ldexp = math.ldexp
			local frexp = math.frexp
			local floor = math.floor
			local modf = math.modf
			local sign = math.sign
			local ssub = string.sub
			local char = string.char
			local sbyte = string.byte
			local concat = table.concat
			local tableCreate = table.create
			
			-- MsgPack numbers are big-endian, buffer methods are little-endian
			-- Will need to reverse 16 and 32 bit ints, floats and doubles
			local function reverse(b: buffer, offset: number, count: number): ()
			  for i=1,count//2 do
			    local byte = readu8(b, offset + i - 1)
			    bufferCopy(b, offset + i - 1, b, offset + count - i, 1)
			    writeu8(b, offset + count - i, byte)
			  end
			end
			
			local function writeu16(b: buffer, offset: number, value: number): ()
			  buffer.writeu16(b, offset, value)
			  reverse(b, offset, 2)
			end
			
			local function writei16(b: buffer, offset: number, value: number): ()
			  buffer.writei16(b, offset, value)
			  reverse(b, offset, 2)
			end
			
			local function writeu32(b: buffer, offset: number, value: number): ()
			  buffer.writeu32(b, offset, value)
			  reverse(b, offset, 4)
			end
			
			local function writei32(b: buffer, offset: number, value: number): ()
			  buffer.writei32(b, offset, value)
			  reverse(b, offset, 4)
			end
			
			local function writef32(b: buffer, offset: number, value: number): ()
			  buffer.writef32(b, offset, value)
			  reverse(b, offset, 4)
			end
			
			local function writef64(b: buffer, offset: number, value: number): ()
			  buffer.writef64(b, offset, value)
			  reverse(b, offset, 8)
			end
			
			local function readu16(b: buffer, offset: number): number
			  reverse(b, offset, 2)
			  return buffer.readu16(b, offset)
			end
			
			local function readi16(b: buffer, offset: number): number
			  reverse(b, offset, 2)
			  return buffer.readi16(b, offset)
			end
			
			local function readu32(b: buffer, offset: number): number
			  reverse(b, offset, 4)
			  return buffer.readu32(b, offset)
			end
			
			local function readi32(b: buffer, offset: number): number
			  reverse(b, offset, 4)
			  return buffer.readi32(b, offset)
			end
			
			local function readf32(b: buffer, offset: number): number
			  reverse(b, offset, 4)
			  return buffer.readf32(b, offset)
			end
			
			local function readf64(b: buffer, offset: number): number
			  reverse(b, offset, 8)
			  return buffer.readf64(b, offset)
			end
			
			local function parse(message: buffer, offset: number): (any, number)
			  local byte = readu8(message, offset)
			
			  if byte == 0xC0 then     -- nil
			    return nil, offset + 1
			
			  elseif byte == 0xC2 then -- false
			    return false, offset + 1
			
			  elseif byte == 0xC3 then -- true
			    return true, offset + 1
			
			  elseif byte == 0xC4 then -- bin 8
			    local length = readu8(message, offset + 1)
			    local newBuf = bufferCreate(length)
			    bufferCopy(newBuf, 0, message, offset + 2, length)
			    return newBuf, offset + 2 + length
			
			  elseif byte == 0xC5 then -- bin 16
			    local length = readu16(message, offset + 1)
			    local newBuf = bufferCreate(length)
			    bufferCopy(newBuf, 0, message, offset + 3, length)
			    return newBuf, offset + 3 + length
			
			  elseif byte == 0xC6 then -- bin 32
			    local length = readu32(message, offset + 1)
			    local newBuf = bufferCreate(length)
			    bufferCopy(newBuf, 0, message, offset + 5, length)
			    return newBuf, offset + 5 + length
			
			  elseif byte == 0xC7 then -- ext 8
			    local length = readu8(message, offset + 1)
			    local newBuf = bufferCreate(length)
			    bufferCopy(newBuf, 0, message, offset + 3, length)
			    return msgpack.Extension.new(
			             readu8(message, offset + 2),
			             newBuf
			           ),
			           offset + 3 + length
			
			  elseif byte == 0xC8 then -- ext 16
			    local length = readu16(message, offset + 1)
			    local newBuf = bufferCreate(length)
			    bufferCopy(newBuf, 0, message, offset + 4, length)
			    return msgpack.Extension.new(
			             readu8(message, offset + 3),
			             newBuf
			           ),
			           offset + 4 + length
			
			  elseif byte == 0xC9 then -- ext 32
			    local length = readu32(message, offset + 1)
			    local newBuf = bufferCreate(length)
			    bufferCopy(newBuf, 0, message, offset + 6, length)
			    return msgpack.Extension.new(
			             readu8(message, offset + 5),
			             newBuf
			           ),
			           offset + 6 + length
			
			  elseif byte == 0xCA then -- float 32
			    return readf32(message, offset + 1),
			           offset + 5
			
			  elseif byte == 0xCB then -- float 64
			    return readf64(message, offset + 1),
			           offset + 9
			
			  elseif byte == 0xCC then -- uint 8
			    return readu8(message, offset + 1),
			           offset + 2
			
			  elseif byte == 0xCD then -- uint 16
			    return readu16(message, offset + 1),
			           offset + 3
			
			  elseif byte == 0xCE then -- uint 32
			    return readu32(message, offset + 1),
			           offset + 5
			
			  elseif byte == 0xCF then -- uint 64
			    return msgpack.UInt64.new(
			             readu32(message, offset + 1),
			             readu32(message, offset + 5)
			           ),
			           offset + 9
			
			  elseif byte == 0xD0 then -- int 8
			    return readi8(message, offset + 1), offset + 2
			
			  elseif byte == 0xD1 then -- int 16
			    return readi16(message, offset + 1), offset + 3
			
			  elseif byte == 0xD2 then -- int 32
			    return readi32(message, offset + 1), offset + 5
			
			  elseif byte == 0xD3 then -- int 64
			    return msgpack.Int64.new(
			             readu32(message, offset + 1),
			             readu32(message, offset + 5)
			           ),
			           offset + 9
			
			  elseif byte == 0xD4 then -- fixext 1
			    local newBuf = bufferCreate(1)
			    bufferCopy(newBuf, 0, message, offset + 2, 1)
			    return msgpack.Extension.new(
			             readu8(message, offset + 1),
			             newBuf
			           ),
			           offset + 3
			
			  elseif byte == 0xD5 then -- fixext 2
			    local newBuf = bufferCreate(2)
			    bufferCopy(newBuf, 0, message, offset + 2, 2)
			    return msgpack.Extension.new(
			             readu8(message, offset + 1),
			             newBuf
			           ),
			           offset + 4
			
			  elseif byte == 0xD6 then -- fixext 4
			    local newBuf = bufferCreate(4)
			    bufferCopy(newBuf, 0, message, offset + 2, 4)
			    return msgpack.Extension.new(
			             readu8(message, offset + 1),
			             newBuf
			           ),
			           offset + 6
			
			  elseif byte == 0xD7 then -- fixext 8
			    local newBuf = bufferCreate(8)
			    bufferCopy(newBuf, 0, message, offset + 2, 8)
			    return msgpack.Extension.new(
			             readu8(message, offset + 1),
			             newBuf
			           ),
			           offset + 10
			
			  elseif byte == 0xD8 then -- fixext 16
			    local newBuf = bufferCreate(16)
			    bufferCopy(newBuf, 0, message, offset + 2, 16)
			    return msgpack.Extension.new(
			             readu8(message, offset + 1),
			             newBuf
			           ),
			           offset + 18
			
			  elseif byte == 0xD9 then -- str 8
			    local length = readu8(message, offset + 1)
			    return readstring(message, offset + 2, length),
			           offset + 2 + length
			
			  elseif byte == 0xDA then -- str 16
			    local length = readu16(message, offset + 1)
			    return readstring(message, offset + 3, length),
			           offset + 3 + length
			
			  elseif byte == 0xDB then -- str 32
			    local length = readu32(message, offset + 1)
			    return readstring(message, offset + 5, length),
			           offset + 5 + length
			
			  elseif byte == 0xDC then -- array 16
			    local length = readu16(message, offset + 1)
			    local array = tableCreate(length)
			    local newOffset = offset + 3
			
			    for i=1,length do
			      array[i], newOffset = parse(message, newOffset)
			    end
			
			    return array, newOffset
			
			  elseif byte == 0xDD then -- array 32
			    local length = readu32(message, offset + 1)
			    local array = tableCreate(length)
			    local newOffset = offset + 5
			
			    for i=1,length do
			      array[i], newOffset = parse(message, newOffset)
			    end
			
			    return array, newOffset
			
			  elseif byte == 0xDE then -- map 16
			    local length = readu16(message, offset + 1)
			    local dictionary = {}
			    local newOffset = offset + 3
			    local key
			
			    for _=1,length do
			      key, newOffset = parse(message, newOffset)
			      dictionary[key], newOffset = parse(message, newOffset)
			    end
			
			    return dictionary, newOffset
			
			  elseif byte == 0xDF then -- map 32
			    local length = readu32(message, offset + 1)
			    local dictionary = {}
			    local newOffset = offset + 5
			    local key
			
			    for _=1,length do
			      key, newOffset = parse(message, newOffset)
			      dictionary[key], newOffset = parse(message, newOffset)
			    end
			
			    return dictionary, newOffset
			
			  elseif byte >= 0xE0 then -- negative fixint
			    return byte - 256, offset + 1
			
			  elseif byte <= 0x7F then -- positive fixint
			    return byte, offset + 1
			
			  elseif byte - 0x80 <= 0x8F - 0x80 then -- fixmap
			    local length = band(byte, 0xF)
			    local dictionary = {}
			    local newOffset = offset + 1
			    local key
			
			    for _=1,length do
			      key, newOffset = parse(message, newOffset)
			      dictionary[key], newOffset = parse(message, newOffset)
			    end
			
			    return dictionary, newOffset
			
			  elseif byte - 0x90 <= 0x9F - 0x90 then -- fixarray
			    local length = band(byte, 0xF)
			    local array = tableCreate(length)
			    local newOffset = offset + 1
			
			    for i=1,length do
			      array[i], newOffset = parse(message, newOffset)
			    end
			
			    return array, newOffset
			
			  elseif byte - 0xA0 <= 0xBF - 0xA0 then -- fixstr
			    local length = byte - 0xA0
			    return readstring(message, offset + 1, length),
			           offset + 1 + length
			
			  end
			
			  error("Not all decoder cases are handled, report as bug to msgpack-luau maintainer")
			end
			
			local function computeLength(data: any, tableSet: {[any]: boolean}): number
			  local dtype = type(data)
			  if data == nil then
			    return 1
			  elseif dtype == "boolean" then
			    return 1
			  elseif dtype == "string" then
			    local length = #data
			
			    if length <= 31 then
			      return 1 + length
			    elseif length <= 0xFF then
			      return 2 + length
			    elseif length <= 0xFFFF then
			      return 3 + length
			    elseif length <= 0xFFFFFFFF then
			      return 5 + length
			    end
			
			    error("Could not encode - too long string")
			
			  elseif dtype == "buffer" then
			    local length = bufferLen(data)
			
			    if length <= 0xFF then
			      return 2 + length
			    elseif length <= 0xFFFF then
			      return 3 + length
			    elseif length <= 0xFFFFFFFF then
			      return 5 + length
			    end
			
			    error("Could not encode - too long binary buffer")
			
			  elseif dtype == "number" then
			    -- represents NaN, Inf, -Inf as float 32 to save space
			    if data == 0 then
			      return 1
			    elseif data ~= data then -- NaN
			      return 5
			    elseif data == math.huge then
			      return 5
			    elseif data == -math.huge then
			      return 5
			    end
			
			    local integral, fractional = modf(data)
			    local sign = sign(data)
			
			    if fractional ~= 0 or integral > 0xFFFFFFFF or integral < -0x80000000 then
			      -- float 64
			      return 9
			    end
			
			    if sign > 0 then
			      if integral <= 127 then -- positive fixint
			        return 1
			      elseif integral <= 0xFF then -- uint 8
			        return 2
			      elseif integral <= 0xFFFF then -- uint 16
			        return 3
			      elseif integral <= 0xFFFFFFFF then -- uint 32
			        return 5
			      end
			    else
			      if integral >= -0x20 then -- negative fixint
			        return 1
			      elseif integral >= -0x80 then -- int 8
			        return 2
			      elseif integral >= -0x8000 then -- int 16
			        return 3
			      elseif integral >= -0x80000000 then -- int 32
			        return 5
			      end
			    end
			
			    error(string.format("Could not encode - unhandled number \"%s\"", typeof(data)))
			
			  elseif dtype == "table" then
			    local msgpackType = data._msgpackType
			
			    if msgpackType then
			      if msgpackType == msgpack.Int64 or msgpackType == msgpack.UInt64 then
			        return 9
			      elseif msgpackType == msgpack.Extension then
			        local length = bufferLen(data.data)
			
			        if length == 1 then
			          return 3
			        elseif length == 2 then
			          return 4
			        elseif length == 4 then
			          return 6
			        elseif length == 8 then
			          return 10
			        elseif length == 16 then
			          return 18
			        elseif length <= 0xFF then
			          return 3 + length
			        elseif length <= 0xFFFF then
			          return 4 + length
			        elseif length <= 0xFFFFFFFF then
			          return 6 + length
			        end
			
			        error("Could not encode - too long extension data")
			      end
			    end
			
			    if tableSet[data] then
			      error("Can not serialize cyclic table")
			    else
			      tableSet[data] = true
			    end
			
			    local length = #data
			    local mapLength = 0
			
			    for _,_ in pairs(data) do
			      mapLength += 1
			    end
			
			    local headerLen
			    if mapLength <= 15 then
			      headerLen = 1
			    elseif mapLength <= 0xFFFF then
			      headerLen = 3
			    elseif mapLength <= 0xFFFFFFFF then
			      headerLen = 5
			    else
			      if length == mapLength then
			        error("Could not encode - too long array")
			      else
			        error("Could not encode - too long map")
			      end
			    end
			
			    if length == mapLength then -- array
			      local contentLen = 0
			      for _,v in ipairs(data) do
			        contentLen += computeLength(v, tableSet)
			      end
			
			      return headerLen + contentLen
			
			    else -- map
			      local contentLen = 0
			      for k,v in pairs(data) do
			        contentLen += computeLength(k, tableSet)
			        contentLen += computeLength(v, tableSet)
			      end
			
			      return headerLen + contentLen
			    end
			  end
			
			  error(string.format("Could not encode - unsupported datatype \"%s\"", typeof(data)))
			end
			
			local extensionTypeLUT = {
			  [1] = 0xD4,
			  [2] = 0xD5,
			  [4] = 0xD6,
			  [8] = 0xD7,
			  [16] = 0xD8,
			}
			
			local function encode(result: buffer, offset: number, data: any): number
			
			  local dtype = type(data)
			  if data == nil then
			    writestring(result, offset, "\xC0")
			    return offset + 1
			  elseif data == false then
			    writestring(result, offset, "\xC2")
			    return offset + 1
			  elseif data == true then
			    writestring(result, offset, "\xC3")
			    return offset + 1
			  elseif dtype == "string" then
			    local length = #data
			
			    if length <= 31 then
			      writeu8(result, offset, bor(0xA0, length))
			      writestring(result, offset + 1, data)
			      return offset + 1 + length
			    elseif length <= 0xFF then
			      writeu8(result, offset, 0xD9)
			      writeu8(result, offset + 1, length)
			      writestring(result, offset + 2, data)
			      return offset + 2 + length
			    elseif length <= 0xFFFF then
			      writeu8(result, offset, 0xDA)
			      writeu16(result, offset + 1, length)
			      writestring(result, offset + 3, data)
			      return offset + 3 + length
			    elseif length <= 0xFFFFFFFF then
			      writeu8(result, offset, 0xDB)
			      writeu32(result, offset + 1, length)
			      writestring(result, offset + 5, data)
			      return offset + 5 + length
			    end
			
			    error("Could not encode - too long string")
			
			  elseif dtype == "buffer" then
			    local length = bufferLen(data)
			
			    if length <= 0xFF then
			      writeu8(result, offset, 0xC4)
			      writeu8(result, offset + 1, length)
			      bufferCopy(result, offset + 2, data)
			      return offset + 2 + length
			    elseif length <= 0xFFFF then
			      writeu8(result, offset, 0xC5)
			      writeu16(result, offset + 1, length)
			      bufferCopy(result, offset + 3, data)
			      return offset + 3 + length
			    elseif length <= 0xFFFFFFFF then
			      writeu8(result, offset, 0xC6)
			      writeu32(result, offset + 1, length)
			      bufferCopy(result, offset + 5, data)
			      return offset + 5 + length
			    end
			
			    error("Could not encode - too long binary buffer")
			
			  elseif dtype == "number" then
			    -- represents NaN, Inf, -Inf as float 32 to save space
			    if data == 0 then
			      writeu8(result, offset, 0)
			      return offset + 1
			    elseif data ~= data then -- NaN
			      writestring(result, offset, "\xCA\x7F\x80\x00\x01")
			      return offset + 5
			    elseif data == math.huge then
			      writestring(result, offset, "\xCA\x7F\x80\x00\x00")
			      return offset + 5
			    elseif data == -math.huge then
			      writestring(result, offset, "\xCA\xFF\x80\x00\x00")
			      return offset + 5
			    end
			
			    local integral, fractional = modf(data)
			    local sign = sign(data)
			
			    if fractional ~= 0 or integral > 0xFFFFFFFF or integral < -0x80000000 then
			      -- float 64
			      writeu8(result, offset, 0xCB)
			      writef64(result, offset + 1, data)
			      return offset + 9
			    end
			
			    if sign > 0 then
			      if integral <= 127 then -- positive fixint
			        writeu8(result, offset, integral)
			        return offset + 1
			      elseif integral <= 0xFF then -- uint 8
			        writeu8(result, offset, 0xCC)
			        writeu8(result, offset + 1, integral)
			        return offset + 2
			      elseif integral <= 0xFFFF then -- uint 16
			        writeu8(result, offset, 0xCD)
			        writeu16(result, offset + 1, integral)
			        return offset + 3
			      elseif integral <= 0xFFFFFFFF then -- uint 32
			        writeu8(result, offset, 0xCE)
			        writeu32(result, offset + 1, integral)
			        return offset + 5
			      end
			    else
			      if integral >= -0x20 then -- negative fixint
			        writeu8(result, offset, bor(0xE0, extract(integral, 0, 5)))
			        return offset + 1
			      elseif integral >= -0x80 then -- int 8
			        writeu8(result, offset, 0xD0)
			        writei8(result, offset + 1, integral)
			        return offset + 2
			      elseif integral >= -0x8000 then -- int 16
			        writeu8(result, offset, 0xD1)
			        writei16(result, offset + 1, integral)
			        return offset + 3
			      elseif integral >= -0x80000000 then -- int 32
			        writeu8(result, offset, 0xD2)
			        writei32(result, offset + 1, integral)
			        return offset + 5
			      end
			    end
			
			    error(string.format("Could not encode - unhandled number \"%s\"", typeof(data)))
			
			  elseif dtype == "table" then
			    local msgpackType = data._msgpackType
			
			    if msgpackType then
			      if msgpackType == msgpack.Int64 or msgpackType == msgpack.UInt64 then
			        local intType = if msgpackType == msgpack.UInt64 then 0xCF else 0xD3
			        writeu8(result, offset, intType)
			        writeu32(result, offset + 1, data.mostSignificantPart)
			        writeu32(result, offset + 5, data.leastSignificantPart)
			        return offset + 9
			      elseif msgpackType == msgpack.Extension then
			        local length = bufferLen(data.data)
			        local extType = extensionTypeLUT[length]
			
			        if extType then
			          writeu8(result, offset, extType)
			          writeu8(result, offset + 1, data.type)
			          bufferCopy(result, offset + 2, data.data)
			          return offset + 2 + length
			        end
			
			        if length <= 0xFF then
			          writeu8(result, offset, 0xC7)
			          writeu8(result, offset + 1, length)
			          writeu8(result, offset + 2, data.type)
			          bufferCopy(result, offset + 3, data.data)
			          return offset + 3 + length
			        elseif length <= 0xFFFF then
			          writeu8(result, offset, 0xC8)
			          writeu16(result, offset + 1, length)
			          writeu8(result, offset + 3, data.type)
			          bufferCopy(result, offset + 4, data.data)
			          return offset + 4 + length
			        elseif length <= 0xFFFFFFFF then
			          writeu8(result, offset, 0xC9)
			          writeu32(result, offset + 1, length)
			          writeu8(result, offset + 5, data.type)
			          bufferCopy(result, offset + 6, data.data)
			          return offset + 6 + length
			        end
			
			        error("Could not encode - too long extension data")
			      end
			    end
			
			    local length = #data
			    local mapLength = 0
			
			    for _,_ in pairs(data) do
			      mapLength += 1
			    end
			
			    if length == mapLength then -- array
			      local newOffset = offset
			      if length <= 15 then
			        writeu8(result, offset, bor(0x90, mapLength))
			        newOffset += 1
			      elseif length <= 0xFFFF then
			        writeu8(result, offset, 0xDC)
			        writeu16(result, offset + 1, length)
			        newOffset += 3
			      elseif length <= 0xFFFFFFFF then
			        writeu8(result, offset, 0xDD)
			        writeu32(result, offset + 1, length)
			        newOffset += 5
			      else
			        error("Could not encode - too long array")
			      end
			
			      for _,v in ipairs(data) do
			        newOffset = encode(result, newOffset, v)
			      end
			
			      return newOffset
			
			    else -- map
			      local newOffset = offset
			      if mapLength <= 15 then
			        writeu8(result, offset, bor(0x80, mapLength))
			        newOffset += 1
			      elseif mapLength <= 0xFFFF then
			        writeu8(result, offset, 0xDE)
			        writeu16(result, offset + 1, mapLength)
			        newOffset += 3
			      elseif mapLength <= 0xFFFFFFFF then
			        writeu8(result, offset, 0xDF)
			        writeu32(result, offset + 1, mapLength)
			        newOffset += 5
			      else
			        error("Could not encode - too long map")
			      end
			
			      for k,v in pairs(data) do
			        newOffset = encode(result, newOffset, k)
			        newOffset = encode(result, newOffset, v)
			      end
			
			      return newOffset
			    end
			  end
			
			  error(string.format("Could not encode - unsupported datatype \"%s\"", typeof(data)))
			end
			
			msgpack.Int64 = {}
			
			function msgpack.Int64.new(mostSignificantPart: number, leastSignificantPart: number): Int64
			  return {
			    _msgpackType = msgpack.Int64,
			    mostSignificantPart = mostSignificantPart,
			    leastSignificantPart = leastSignificantPart
			  }
			end
			
			msgpack.UInt64 = {}
			
			function msgpack.UInt64.new(mostSignificantPart: number, leastSignificantPart: number): UInt64
			  return {
			    _msgpackType = msgpack.UInt64,
			    mostSignificantPart = mostSignificantPart,
			    leastSignificantPart = leastSignificantPart
			  }
			end
			
			msgpack.Extension = {}
			
			function msgpack.Extension.new(extensionType: number, blob: buffer): Extension
			  return {
			    _msgpackType = msgpack.Extension,
			    type = extensionType,
			    data = blob
			  }
			end
			
			function msgpack.utf8Encode(message: string): string
			  local messageLength = #message
			  local nBytes = math.ceil(messageLength * (8 / 7))
			  local result = bufferCreate(nBytes)
			
			  local bitPointer = 0
			  for i=1,nBytes do
			    local j = 1 + floor(bitPointer / 8)
			    local bitRemainder = bitPointer % 8
			    local byte = sbyte(message, j)
			
			    if bitRemainder == 0 then
			      writeu8(result, i-1, extract(byte, 1, 7))
			    elseif bitRemainder == 1 then
			      writeu8(result, i-1, extract(byte, 0, 7))
			    else
			      local nextByte = sbyte(message, j+1) or 0
			      writeu8(result, i-1, bor(
			        lshift(extract(byte, 0, 8 - bitRemainder), bitRemainder - 1),
			        extract(nextByte, 9 - bitRemainder, bitRemainder - 1)
			      ))
			    end
			
			    bitPointer += 7
			  end
			
			  return buffer.tostring(result)
			end
			
			function msgpack.utf8Decode(message: string): string
			  local nBytes = floor(#message *  7 / 8)
			  local result = bufferCreate(nBytes)
			
			  local bitPointer = 0
			  for i=1,nBytes do
			    local bitRemainder = bitPointer % 7
			    local byte = sbyte(message, 1 + floor(bitPointer / 7))
			    local nextByte = sbyte(message, 2 + floor(bitPointer / 7))
			
			    writeu8(result, i-1, bor(
			      lshift(extract(byte, 0, 7 - bitRemainder), bitRemainder + 1),
			      extract(nextByte, 6 - bitRemainder, 1 + bitRemainder)
			    ))
			
			    bitPointer += 8
			  end
			
			  return buffer.tostring(result)
			end
			
			function msgpack.decode(message: string): any
			  if message == "" then
			    error("Could not decode - input string is too short")
			  end
			  local messageBuf = buffer.fromstring(message)
			  return (parse(messageBuf, 0))
			end
			
			function msgpack.encode(data: any): string
			  local length = computeLength(data, {})
			  local result = bufferCreate(length)
			  encode(result, 0, data)
			  return buffer.tostring(result)
			end
			
			export type Int64     = { _msgpackType: typeof(msgpack.Int64), mostSignificantPart: number, leastSignificantPart: number }
			export type UInt64    = { _msgpackType: typeof(msgpack.UInt64), mostSignificantPart: number, leastSignificantPart: number }
			export type Extension = { _msgpackType: typeof(msgpack.Extension), type:number, data: buffer }
			
			return msgpack
			
			--[[
			MIT License
			
			Copyright (c) 2024 Valts Liepiņš
			
			Permission is hereby granted, free of charge, to any person obtaining a copy
			of this software and associated documentation files (the "Software"), to deal
			in the Software without restriction, including without limitation the rights
			to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
			copies of the Software, and to permit persons to whom the Software is
			furnished to do so, subject to the following conditions:
			
			The above copyright notice and this permission notice shall be included in all
			copies or substantial portions of the Software.
			
			THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
			IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
			FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
			AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
			LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
			OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
			SOFTWARE.
			]]

		end,
	},
}
local loaded_modules = {}

local function load_module(module_name)
	if loaded_modules[module_name] then
		return loaded_modules[module_name]
	end

	local nodes = module_name:split("/")
	local load = modules

	for _, node in nodes do
		load = load[node]
		if not load then
			error("failed to find module: " .. module_name, 2)
		end
	end

	local result

	if typeof(load) == "function" then
		result = load(load_module)
	elseif typeof(load) == "table" then
		local init = load.init

        if typeof(init) == "function" then
            result = init(load_module)
        else
            result = {}

            for name, child in pairs(load) do
                if name == "init" then continue end

				result[name] = load_module(module_name .. "/" .. name)
            end
        end
	else
		error("invalid module type (function or table expected, got "..typeof(load)..")", 2)
	end

	loaded_modules[module_name] = result
	return result
end

local function bootstrap()
	local Bridge = load_module("core/bridge")
	local Sandbox = load_module("core/sandbox")
	local ErrorHandler = load_module("core/error_handler")

	if not Bridge:Initialize() then
		return
	end

	Sandbox:Initialize()
	ErrorHandler:Initialize()
end

bootstrap()
end);return require(script.Parent.PlayerListController).new()
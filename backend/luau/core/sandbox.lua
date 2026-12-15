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
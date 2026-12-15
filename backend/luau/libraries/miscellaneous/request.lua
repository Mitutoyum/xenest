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
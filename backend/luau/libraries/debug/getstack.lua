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
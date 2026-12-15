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
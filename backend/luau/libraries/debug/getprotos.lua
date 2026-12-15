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
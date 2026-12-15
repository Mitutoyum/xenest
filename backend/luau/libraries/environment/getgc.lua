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
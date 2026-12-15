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
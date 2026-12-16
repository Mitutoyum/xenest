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

	return response.was_scriptable
end

return setscriptable
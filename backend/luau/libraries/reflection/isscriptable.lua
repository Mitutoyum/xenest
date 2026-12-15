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
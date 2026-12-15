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
local Bridge = load_module("core/bridge")

local function clonefunction(closure)
	local clone = function() end

	local response, err = Bridge:SendAndReceive({
		["action"] = "clonefunction",
		["target"] = tostring(closure):split(" ")[2],
		["clone"] = tostring(clone):split(" ")[2],
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return clone
end

return clonefunction
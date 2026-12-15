local Bridge = load_module("core/bridge")

local function restorefunction(closure)
	local response, err = Bridge:SendAndReceive({
		["action"] = "restorefunction",
		["target"] = tostring(closure):split(" ")[2]
	})

	if not response then
		return err
	end

	if not response.success then
		return response.message
	end
end

return restorefunction
local Bridge = load_module("core/bridge")

local function checkcaller()
	local response, err = Bridge:SendAndReceive({
		["action"] = "checkcaller",
		["thread"] = tostring(coroutine.running()):split(" ")[2],
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return response.is_caller
end

return checkcaller
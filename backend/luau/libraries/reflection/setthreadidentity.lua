local Bridge = load_module("core/bridge")

local function setthreadidentity(identity)
	identity = math.floor(identity)

	local response, send_error = Bridge:SendAndReceive({
		["action"] = "setthreadidentity",
		["identity"] = identity,
		["thread"] = tostring(coroutine.running()):split(" ")[2]
	})

	if not response then
		return err
	end

	if not response.success then
		return response.message
	end
end

return setthreadidentity
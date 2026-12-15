local Bridge = load_module("core/bridge")

local function getthreadidentity()
	local response, err = Bridge:SendAndReceive({
		["action"] = "getthreadidentity",
		["thread"] = tostring(coroutine.running()):split(" ")[2]
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return response.identity
end

return getthreadidentity
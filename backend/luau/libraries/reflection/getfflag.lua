local Bridge = load_module("core/bridge")

local function getfflag(fflag)
	local response, err = Bridge:SendAndReceive({
		["action"] = "getfflag",
		["fflag"] = fflag
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return response.value
end

return getfflag
local Bridge = load_module("core/bridge")

local function setfflag(fflag, value)
	local response, err = Bridge:SendAndReceive({
		["action"] = "setfflag",
		["fflag"] = fflag,
		["value"] = value
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end
end

return setfflag
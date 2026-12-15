local Bridge = load_module("core/bridge")

local function isfile(path)
	local response, err = Bridge:SendAndReceive({
		["action"] = "isfile",
		["path"] = path
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return response.isfile
end

return isfile
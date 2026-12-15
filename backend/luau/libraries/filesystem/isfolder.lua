local Bridge = load_module("core/bridge")

local function isfolder(path)
	local response, err = Bridge:SendAndReceive({
		["action"] = "isfolder",
		["path"] = path
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return response.isfolder
end

return isfolder
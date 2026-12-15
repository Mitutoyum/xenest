local Bridge = load_module("core/bridge")

local function listfiles(path)
	local response, err = Bridge:SendAndReceive({
		["action"] = "listfiles",
		["path"] = path
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return response.files
end

return listfiles
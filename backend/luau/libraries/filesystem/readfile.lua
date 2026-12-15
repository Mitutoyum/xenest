local Bridge = load_module("core/bridge")

local function readfile(path)
	local response, err = Bridge:SendAndReceive({
		["action"] = "readfile",
		["path"] = path
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return response.content
end

return readfile
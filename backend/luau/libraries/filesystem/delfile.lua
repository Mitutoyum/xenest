local Bridge = load_module("core/bridge")

local function delfile(path)
	local response, err = Bridge:SendAndReceive({
		["action"] = "delfile",
		["path"] = path
	})

	if not response then
		return err
	end

	if not response.success then
		return response.message
	end
end

return delfile
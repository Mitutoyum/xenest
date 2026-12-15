local Bridge = load_module("core/bridge")

local function delfolder(path)
	local response, err = Bridge:SendAndReceive({
		["action"] = "delfolder",
		["path"] = path
	})

	if not response then
		return err
	end

	if not response.success then
		return response.message
	end
end

return delfolder
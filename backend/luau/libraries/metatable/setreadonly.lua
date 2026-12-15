local Bridge = load_module("core/bridge")

local function setreadonly(table, state)
	local response, err = Bridge:SendAndReceive({
		["action"] = "setreadonly",
		["table"] = tostring(table):split(" ")[2],
		["state"] = state
	})

	if not response then
		return err
	end

	if not response.success then
		return response.message
	end
end

return setreadonly
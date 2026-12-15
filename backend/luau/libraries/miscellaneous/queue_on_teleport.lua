local Bridge = load_module("core/bridge")

local function queue_on_teleport(source)
	local response, err = Bridge:SendAndReceive({
		["action"] = "queue_on_teleport",
		["placeholder"] = tostring({ source }):split(" ")[2]
	})

	if not response then
		return err
	end

	if not response.success then
		return response.message
	end
end

return queue_on_teleport
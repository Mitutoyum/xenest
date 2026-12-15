local Bridge = load_module("core/bridge")

local function isreadonly(table)
	local response, send_error = Bridge:SendAndReceive({
		["action"] = "isreadonly",
		["table"] = tostring(table):split(" ")[2]
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return response.readonly
end

return isreadonly
local Bridge = load_module("core/bridge")

local function getrawmetatable(object)
	local placeholder = table.create(2)
	placeholder[1] = object

	local response, err = Bridge:SendAndReceive({
		["action"] = "getrawmetatable",
		["thread"] = tostring(coroutine.running()):split(" ")[2],
		["placeholder"] = tostring(placeholder):split(" ")[2],
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	local metatable = placeholder[2]

	return metatable
end

return getrawmetatable
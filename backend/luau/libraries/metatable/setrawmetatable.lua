local Bridge = load_module("core/bridge")

local function setrawmetatable(object, metatable)
	local response, err = Bridge:SendAndReceive({
		["action"] = "setrawmetatable",
		["thread"] = tostring(coroutine.running()):split(" ")[2],
		["placeholder"] = tostring({ object, metatable }):split(" ")[2],
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return object
end

return setrawmetatable
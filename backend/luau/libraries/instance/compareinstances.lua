local Bridge = load_module("core/bridge")

local function compareinstances(object1, object2)
	local placeholder = table.create(2)
	placeholder[1] = object1
	placeholder[2] = object2

	local response, err = Bridge:SendAndReceive({
		["action"] = "compareinstances",
		["placeholder"] = tostring(placeholder):split(" ")[2]
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return response.equal
end

return compareinstances
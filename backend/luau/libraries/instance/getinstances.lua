local Bridge = load_module("core/bridge")

local function getinstances()
	local placeholder = table.create(1)

	local response, err = Bridge:SendAndReceive({
		["action"] = "get_pushtable",
		["thread"] = tostring(coroutine.running()):split(" ")[2],
		["placeholder"] = tostring(placeholder):split(" ")[2]
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

    local pushtable = placeholder[1]
	local instances = {}

	for i, v in pairs(pushtable) do
		if typeof(v) == "Instance" then
			table.insert(instances, v)
		end
	end

	return instances
end

return getinstances
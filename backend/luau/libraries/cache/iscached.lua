local Bridge = load_module("core/bridge")

local function iscached(object)
    local placeholder = table.create(1)

	local response, err = Bridge:SendAndReceive({
		["action"] = "get_pushtable",
		["thread"] = tostring(coroutine.running()):split(" ")[2],
		["placeholder"] = tostring(placeholder):split(" ")[2],
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end
	
	if not placeholder[1] or typeof(placeholder) ~= "table" then
		return nil, "invalid push table"
	end

	local pushtable = placeholder[1]

	for i, v in pairs(pushtable) do
		if v == object then
			return true
		end
	end

    return false
end

return iscached
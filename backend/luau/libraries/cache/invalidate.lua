local Bridge = load_module("core/bridge")

local function invalidate(object)
    local placeholder = table.create(1)

	local response, err = Bridge:SendAndReceive({
		["action"] = "get_pushtable",
		["thread"] = tostring(coroutine.running()):split(" ")[2],
		["placeholder"] = tostring(placeholder):split(" ")[2],
	})

	if not response then
		return err
	end

	if not response.success then
		return response.message
	end
	
	if not placeholder[1] or typeof(placeholder) ~= "table" then
		return "invalid push table"
	end

	local pushtable = placeholder[1]

	for i, v in pairs(pushtable) do
		if v == object then
			pushtable[i] = nil
			break
		end
	end
end

return invalidate
local Bridge = load_module("core/bridge")

local function getconstant(closure, index)
	if typeof(closure) == "number" then
        if closure < 1 then
            return nil, "level must be positive"
        end

		local f = debug.info(closure + 1, "f")

		if not f then
			return nil, "level out of range"
		end

		closure = f
	end

	local placeholder = table.create(1)

	local response, err = Bridge:SendAndReceive({
		["action"] = "getconstant",
		["closure"] = tostring(closure):split(" ")[2],
		["index"] = index,
		["placeholder"] = tostring(placeholder):split(" ")[2]
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	local constant = placeholder[1]

	return constant
end

return getconstant
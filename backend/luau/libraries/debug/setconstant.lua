local Bridge = load_module("core/bridge")

local function setconstant(closure, index, value)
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

	local response, err = Bridge:SendAndReceive({
		["action"] = "setconstant",
		["closure"] = tostring(closure):split(" ")[2],
		["index"] = index,
		["placeholder"] = tostring({ value }):split(" ")[2]
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end
end

return setconstant
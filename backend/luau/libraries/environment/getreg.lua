local Bridge = load_module("core/bridge")

local function getreg()
	local placeholder = table.create(1)

	local response, err = Bridge:SendAndReceive({
		["action"] = "getreg",
		["thread"] = tostring(coroutine.running()):split(" ")[2],
		["placeholder"] = tostring(placeholder):split(" ")[2]
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

    local reg = placeholder[1]

	return reg
end

return getreg

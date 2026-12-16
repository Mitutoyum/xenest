local Bridge = load_module("core/bridge")

local function getsenv(script)
	local placeholder = table.create(2)
	placeholder[1] = script

	local response, err = Bridge:SendAndReceive({
		["action"] = "getsenv",
		["placeholder"] = tostring(placeholder):split(" ")[2]
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

    local senv = placeholder[2]

	return senv
end

return getsenv
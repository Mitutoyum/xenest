local Bridge = load_module("core/bridge")

local function getscriptclosure(script)
	local replacement_module = Utils:GetRandomModule()
	local placeholder = { script, replacement_module }

	local response, err = Bridge:SendAndReceive({
		["action"] = "getscriptclosure",
		["placeholder"] = tostring(placeholder):split(" ")[2]
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	if response.empty then
		return nil
	end

	local closure = debug.loadmodule(replacement_module)
	replacement_module:Destroy()

	return closure
end

return getscriptclosure
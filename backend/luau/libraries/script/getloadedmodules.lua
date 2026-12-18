local Bridge = load_module("core/bridge")

local function getloadedmodules()
	local stream = Bridge:CreateStream()

	stream:Send({
		["action"] = "getloadedmodules",
		["thread"] = tostring(coroutine.running()):split(" ")[2]
	})

	local response, err = stream:Receive()

	if not response then
		Bridge:CloseStream(stream)
		return nil, err
	end

	if not response.success then
		Bridge:CloseStream(stream)
		return nil, response.message
	end

	if response.size == 0 then
		Bridge:CloseStream(stream)
		return {}
	end

	local loaded_modules = table.create(response.size)

	stream:Send({
		["placeholder"] = tostring(loaded_modules):split(" ")[2]
	})
	
	local success, err = stream:Wait()

	Bridge:CloseStream(stream)

	if not success then
		return nil, err
	end
	
	return loaded_modules
end

return getloadedmodules
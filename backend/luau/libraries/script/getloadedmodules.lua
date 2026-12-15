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

	local placeholder = buffer.create(response.size)

	stream:Send({
		["placeholder"] = tostring(placeholder):split(" ")[2]
	})
	
	local success, err = stream:Wait()

	Bridge:CloseStream(stream)

	if not success then
		return nil, err
	end

	local loaded_modules = {}
	local module_paths = msgpack.decode(buffer.tostring(placeholder))

	for _, path in pairs(module_paths) do
		local module = Utils:FindFirstChildFromPath(path)

		table.insert(loaded_modules, module)
	end
	
	return loaded_modules
end

return getloadedmodules
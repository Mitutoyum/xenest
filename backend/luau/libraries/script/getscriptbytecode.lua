local Bridge = load_module("core/bridge")


local function getscriptbytecode(script)
	local stream = Bridge:CreateStream()

	stream:Send({
		["action"] = "getscriptbytecode",
		["placeholder"] = tostring({ script }):split(" ")[2]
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
		return nil
	end

	local bytecode_buffer = buffer.create(response.size)

	stream:Send({
		["buffer"] = tostring(bytecode_buffer):split(" ")[2]
	})

	local success, err = stream:Wait()

	Bridge:CloseStream(stream)

	if not success then
		return nil, err
	end

	return buffer.tostring(bytecode_buffer)
end

return getscriptbytecode
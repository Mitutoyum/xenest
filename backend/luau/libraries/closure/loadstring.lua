local Bridge = load_module("core/bridge")
local Utils = load_module("core/utils")

local function loadstring(source, chunk_name)
	chunk_name = chunk_name or Utils:GetRandomString(8)

	local stream = Bridge:CreateStream()

	local module = Utils:GetRandomModule()
	module.Name = (chunk_name ~= nil) and (chunk_name .. "|") or ("|" .. chunk_name)

	stream:Send({
		["action"] = "loadstring",
		["placeholder"] = tostring({ module, source }):split(" ")[2]
	})

	local response, err = stream:Receive()

	if not response then
		Bridge:CloseStream(stream)
		return nil, err, true
	end

	if not response.success then
		Bridge:CloseStream(stream)
		return nil, '[script "'..chunk_name..'"]' .. response.message, false
	end

	local load = require(module)
	
	stream:Notify()
	
	local success, err = stream:Wait()

	module:Destroy()

	Bridge:CloseStream(stream)

	if not success then
		return nil, err, true
	end

	setfenv(load, getfenv(debug.info(2, 'f')))

	return load
end

return loadstring
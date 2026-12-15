local Bridge = load_module("core/bridge")

local function getfunctionhash(closure)
	local response, err = Bridge:SendAndReceive({
		["action"] = "getfunctionhash",
		["target"] = tostring(closure):split(" ")[2],
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	return response.hash
end

return getfunctionhash
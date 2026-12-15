local Bridge = load_module("core/bridge")

local function setstack(level, index, value)
	local closure = debug.info(level + 1, "f")

	if not closure then
		return nil, "level out of range"
	end

	local response, err = Bridge:SendAndReceive({
		["action"] = "setstack",
		["thread"] = tostring(coroutine.running()):split(" ")[2],
		["closure"] = tostring(closure):split(" ")[2],
		["level"] = level + 2,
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

return setstack
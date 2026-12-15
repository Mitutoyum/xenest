local Bridge = load_module("core/bridge")

local function getscriptfromthread(thread)
	local placeholder = table.create(1)

	local response, err = Bridge:SendAndReceive({
		["action"] = "getscriptfromthread",
		["current_thread"] = tostring(coroutine.running()):split(" ")[2],
		["target_thread"] = tostring(thread):split(" ")[2],
		["placeholder"] = tostring(placeholder):split(" ")[2]
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

    local thread_script = placeholder[1]

	if thread_script == script then
		return nil
	end

	return thread_script
end

return getscriptfromthread
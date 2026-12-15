local Utils = load_module("core/utils")
local Bridge = load_module("core/bridge")
local Sandbox = load_module("core/sandbox")

local function isexecutorclosure(closure)
	if table.find(Sandbox.environment, closure) then
    	return true
	end

	local placeholder = table.create(1)

	local response, err = Bridge:SendAndReceive({
		["action"] = "getrenv",
		["thread"] = tostring(coroutine.running()):split(" ")[2],
		["placeholder"] = tostring(placeholder):split(" ")[2]
	})

	if not response then
		return nil, err
	end

	if not response.success then
		return nil, response.message
	end

	local renv = placeholder[1]

	if Utils:RecursiveFind(renv, closure) then
		return false
	end

	return true
end

return isexecutorclosure
local Bridge = load_module("core/bridge")

local getscriptfromthread = load_module("libraries/script/getscriptfromthread")

local function getcallingscript()
    local calling_script, err = getscriptfromthread(coroutine.running())

    if err then
        return nil, err
    end

	if calling_script == script then
		return nil
	end

	return calling_script
end

return getcallingscript

local Utils = load_module("core/utils")

local getcallingscript = load_module("libraries/script/getcallingscript")
local getloadedmodules = load_module("libraries/script/getloadedmodules")
local getscriptbytecode = load_module("libraries/script/getscriptbytecode")
local getscriptclosure = load_module("libraries/script/getscriptclosure")
local getscriptfromthread = load_module("libraries/script/getscriptfromthread")
local getscripthash = load_module("libraries/script/getscripthash")
local getscripts = load_module("libraries/script/getscripts")
local getsenv = load_module("libraries/script/getsenv")

local Script = {}

function Script.getcallingscript()
	local calling_script, err = getcallingscript()

	if err then
		error(err, 2)
	end

	return calling_script
end

function Script.getscriptbytecode(script)
	Utils:Assert(typeof(script) == "Instance", "invalid argument #1 to 'getscriptbytecode' (BaseScript or ModuleScript expected, got " .. typeof(script) .. ") ", 2)
	Utils:Assert(script.ClassName == "LocalScript" or script.ClassName == "ModuleScript", "invalid argument #1 to 'getscriptbytecode' (LocalScript or ModuleScript expected, got " .. script.ClassName .. ") ", 2)

	local bytecode, err = getscriptbytecode(script)

	if err then
		error(err, 2)
	end

	return bytecode
end

function Script.dumpstring(script)
	Utils:Assert(typeof(script) == "Instance", "invalid argument #1 to 'dumpstring' (BaseScript or ModuleScript expected, got " .. typeof(script) .. ") ", 2)
	Utils:Assert(script.ClassName == "LocalScript" or script.ClassName == "ModuleScript", "invalid argument #1 to 'dumpstring' (LocalScript or ModuleScript expected, got " .. script.ClassName .. ") ", 2)

	local bytecode, err = getscriptbytecode(script)

	if err then
		error(err, 2)
	end

	return bytecode
end

function Script.getscripthash(script)
	Utils:Assert(typeof(script) == "Instance", "invalid argument #1 to 'getscripthash' (BaseScript or ModuleScript expected, got " .. typeof(script) .. ") ", 2)
	Utils:Assert(script.ClassName == "LocalScript" or script.ClassName == "ModuleScript", "invalid argument #1 to 'getscripthash' (LocalScript or ModuleScript expected, got " .. script.ClassName .. ") ", 2)

	local hash, err = getscripthash(script)

	if err then
		error(err, 2)
	end

	return hash
end

function Script.getscriptfromthread(thread)
	Utils:Assert(typeof(thread) == "thread", "invalid argument #1 to 'getscriptfromthread' (thread expected, got " .. typeof(thread) .. ") ", 2)

	local thread_script, err = getscriptfromthread(thread)

	if err then
		error(err, 2)
	end

	return thread_script
end

function Script.getsenv(script)
	Utils:Assert(typeof(script) == "Instance", "invalid argument #1 to 'getsenv' (BaseScript or ModuleScript expected, got " .. typeof(script) .. ") ", 2)
	Utils:Assert(script.ClassName == "LocalScript" or script.ClassName == "ModuleScript", "invalid argument #1 to 'getsenv' (LocalScript or ModuleScript expected, got " .. script.ClassName .. ") ", 2)

	local senv, err = getsenv(script)

	if err then
		error(err, 2)
	end

	return senv
end

function Script.getloadedmodules()
	local loaded_modules, err = getloadedmodules()

	if err then
		error(err, 2)
	end

	return loaded_modules
end

function Script.getscripts()
	local scripts, err = getscripts()

	if err then
		error(err, 2)
	end

	return scripts
end

function Script.getscriptclosure(script)
	Utils:Assert(typeof(script) == "Instance", "invalid argument #1 to 'getscriptclosure' (BaseScript or ModuleScript expected, got " .. typeof(script) .. ") ", 2)
	Utils:Assert(script.ClassName == "LocalScript" or script.ClassName == "ModuleScript", "invalid argument #1 to 'getscriptclosure' (LocalScript or ModuleScript expected, got " .. script.ClassName .. ") ", 2)

	local closure, err = getscriptclosure(script)

	if err then
		error(err, 2)
	end

	return closure
end

function Script.getscriptfunction(script)
	Utils:Assert(typeof(script) == "Instance", "invalid argument #1 to 'getscriptfunction' (BaseScript or ModuleScript expected, got " .. typeof(script) .. ") ", 2)
	Utils:Assert(script.ClassName == "LocalScript" or script.ClassName == "ModuleScript", "invalid argument #1 to 'getscriptfunction' (LocalScript or ModuleScript expected, got " .. script.ClassName .. ") ", 2)

	local closure, err = getscriptclosure(script)

	if err then
		error(err, 2)
	end

	return closure
end

return Script
local Utils = load_module("core/utils")

local checkcaller = load_module("libraries/closure/checkcaller")
local clonefunction = load_module("libraries/closure/clonefunction")
local getfunctionhash = load_module("libraries/closure/getfunctionhash")
local hookfunction = load_module("libraries/closure/hookfunction")
local hookmetamethod = load_module("libraries/closure/hookmetamethod")
local iscclosure = load_module("libraries/closure/iscclosure")
local isexecutorclosure = load_module("libraries/closure/isexecutorclosure")
local islclosure = load_module("libraries/closure/islclosure")
local loadstring = load_module("libraries/closure/loadstring")
local newlclosure = load_module("libraries/closure/newlclosure")
local restorefunction = load_module("libraries/closure/restorefunction")

local Closure = {}

function Closure.checkcaller()
	local is_caller, err = checkcaller()

	if err then
		error(err, 2)
	end

	return is_caller
end

function Closure.hookfunction(target, hook)
	Utils:Assert(typeof(target) == "function", "invalid argument #1 to 'hookfunction' (function expected, got " .. typeof(target) .. ")", 2)
	Utils:Assert(typeof(hook) == "function", "invalid argument #2 to 'hookfunction' (function expected, got " .. typeof(hook) .. ")", 2)

	local clone, err = hookfunction(target, hook)

	if err then
		error(err, 2)
	end

	return clone
end

function Closure.replaceclosure(target, hook)
	Utils:Assert(typeof(target) == "function", "invalid argument #1 to 'replaceclosure' (function expected, got " .. typeof(target) .. ")", 2)
	Utils:Assert(typeof(hook) == "function", "invalid argument #2 to 'replaceclosure' (function expected, got " .. typeof(hook) .. ")", 2)

	local clone, err = hookfunction(target, hook)

	if err then
		error(err, 2)
	end

	return clone
end

function Closure.hookmetamethod(object, metamethod_name, hook) -- non perfect
	Utils:Assert(typeof(metamethod_name) == "string", "invalid argument #2 to 'hookmetamethod' (string expected, got " .. typeof(metamethod_name) .. ")", 2)
	Utils:Assert(typeof(hook) == "function", "invalid argument #3 to 'hookmetamethod' (function expected, got " .. typeof(hook) .. ")", 2)

	local original, err = hookmetamethod(object, metamethod_name, hook)

	if err then
		error(err, 2)
	end

	return original
end

function Closure.restorefunction(closure)
	Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'restorefunction' (function expected, got " .. typeof(closure) .. ")", 2)

	local err = restorefunction(closure)

	if err then
		error(err, 2)
	end
end

function Closure.clonefunction(closure)
	Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'clonefunction' (function expected, got " .. typeof(closure) .. ")", 2)

	local clone, err = clonefunction(closure)

	if err then
		error(err, 2)
	end

	return clone
end

function Closure.getfunctionhash(closure)
	Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'getfunctionhash' (function expected, got " .. typeof(closure) .. ")", 2)

	local hash, err = getfunctionhash(closure)

	if err then
		error(err, 2)
	end

	return hash
end


function Closure.iscclosure(closure)
	Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'iscclosure' (function expected, got " .. typeof(closure) .. ")", 2)

	local is_c, err = iscclosure(closure)

	if err then
		error(err, 2)
	end

	return is_c
end

function Closure.islclosure(closure)
	Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'islclosure' (function expected, got " .. typeof(closure) .. ")", 2)

	local is_l, err = islclosure(closure)

	if err then
		error(err, 2)
	end

	return is_l
end

function Closure.isexecutorclosure(closure)
	Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'isexecutorfunction' (function expected, got " .. typeof(closure) .. ")", 2)

	local is_executor, err = isexecutorclosure(closure)

	if err then
		error(err, 2)
	end

	return is_executor
end

function Closure.checkclosure(closure)
	Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'checkclosure' (function expected, got " .. typeof(closure) .. ")", 2)

	local is_executor, err = isexecutorclosure(closure)

	if err then
		error(err, 2)
	end

	return is_executor
end

function Closure.isourclosure(closure)
	Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'isourclosure' (function expected, got " .. typeof(closure) .. ")", 2)

	local is_executor, err = isexecutorclosure(closure)

	if err then
		error(err, 2)
	end

	return is_executor
end

function Closure.newlclosure(closure)
	Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'newlclosure' (function expected, got " .. typeof(closure) .. ")", 2)

	return newlclosure(closure)
end

function Closure.loadstring(source, chunk_name)
	Utils:Assert(typeof(source) == "string", "invalid argument #1 to 'loadstring' (string expected, got " .. typeof(source) .. ") ", 2)

	if chunk_name ~= nil then
		Utils:Assert(typeof(chunk_name) == "string", "invalid argument #2 to 'loadstring' (string expected, got " .. typeof(chunk_name) .. ") ", 2)
	end

	local chunk, err, is_sys_err = loadstring(source, chunk_name)

	if is_sys_err then
		error(err, 2)
	end

	return chunk, err
end

-- not possible externally without shellcode
-- function Closure.newcclosure(closure)
-- 	Utils:Assert(typeof(closure) == "function", "invalid argument #1 to 'newcclosure' (function expected, got " .. typeof(closure) .. ")", 2)

-- end

return Closure
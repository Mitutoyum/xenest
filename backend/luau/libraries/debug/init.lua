local Utils = load_module("core/utils")

local getconstant = load_module("libraries/debug/getconstant")
local getconstants = load_module("libraries/debug/getconstants")
local getproto = load_module("libraries/debug/getproto")
local getprotos = load_module("libraries/debug/getprotos")
local getstack = load_module("libraries/debug/getstack")
local getupvalue = load_module("libraries/debug/getupvalue")
local getupvalues = load_module("libraries/debug/getupvalues")
local setconstant = load_module("libraries/debug/setconstant")
local setstack = load_module("libraries/debug/setstack")
local setupvalue = load_module("libraries/debug/setupvalue")

local Debug = {}

Debug.debug = {}
setmetatable(Debug.debug, {
	__index = debug -- redirect missing functions to the original debug library
})

function Debug.debug.getconstant(closure, index)
	Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getconstant' (function or number expected, got " .. typeof(closure) .. ")", 2)
	Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.getconstant' (number expected, got " .. typeof(index) .. ")", 2)
	Utils:Assert(index >= 1, "index must be positive", 2)

	local constant, err = getconstant(closure, index)

	if err then
		error(err, 2)
	end

	return constant
end

function Debug.debug.getconstants(closure)
	Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getconstants' (function or number expected, got " .. typeof(closure) .. ")", 2)

	local constants, err = getconstants(closure)

	if err then
		error(err, 2)
	end

	return constants
end

function Debug.debug.getproto(closure, index, activated)
	Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getproto' (function or number expected, got " .. typeof(closure) .. ")", 2)
	Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.getproto' (number expected, got " .. typeof(index) .. ")", 2)

	activated = activated or false
	Utils:Assert(typeof(activated) == "boolean", "invalid argument #3 to 'debug.getproto' (boolean expected, got " .. typeof(activated) .. ")", 2)

	Utils:Assert(index >= 1, "index must be positive", 2)

	local proto, err = getproto(closure, index, activated)

	if err then
		error(err, 2)
	end

	return proto
end

function Debug.debug.getprotos(closure)
	Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getprotos' (function or number expected, got " .. typeof(closure) .. ")", 2)

	local protos, err = getprotos(closure)

	if err then
		error(err, 2)
	end

	return protos
end

function Debug.debug.getstack(level, index)
	Utils:Assert(typeof(level) == "number", "invalid argument #1 to 'debug.getstack' (number expected, got " .. typeof(level) .. ")", 2)
	Utils:Assert(level >= 1, "level must be positive", 2)

	if index then
		Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.getstack' (number expected, got " .. typeof(index) .. ")", 2)
		Utils:Assert(index >= 1, "index must be positive", 2)
	end

	local stack, err = getstack(level + 1, index)

	if err then
		error(err, 2)
	end

	return stack
end

function Debug.debug.getupvalue(closure, index)
	Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getupvalue' (function or number expected, got " .. typeof(closure) .. ")", 2)
	Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.getupvalue' (number expected, got " .. typeof(index) .. ")", 2)
	Utils:Assert(index >= 1, "index must be positive", 2)

	local upvalue, err = getupvalue(closure, index)

	if err then
		error(err, 2)
	end

	return upvalue
end

function Debug.debug.getupvalues(closure)
	Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getupvalues' (function or number expected, got " .. typeof(closure) .. ")", 2)

	local upvalues, err = getupvalues(closure)
	
	if err then
		error(err, 2)
	end

	return upvalues
end

function Debug.debug.setconstant(closure, index, value)
	Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.setconstant' (function or number expected, got " .. typeof(closure) .. ")", 2)
	Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.setconstant' (number expected, got " .. typeof(index) .. ")", 2)
	Utils:Assert(typeof(value) == "number" or typeof(value) == "string" or typeof(value) == "boolean" or value == nil, "invalid argument #3 to 'debug.setconstant' (string or number or boolean or nil expected, got " .. typeof(value) .. ")", 2)
	Utils:Assert(index >= 1, "index must be positive", 2)

	local err = setconstant(closure, index, value)

	if err then
		error(err, 2)
	end
end

function Debug.debug.setstack(level, index, value)
	Utils:Assert(typeof(level) == "number", "invalid argument #1 to 'debug.setstack' (number expected, got " .. typeof(level) .. ")", 2)
	Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.setstack' (number expected, got " .. typeof(index) .. ")", 2)
	Utils:Assert(level >= 1, "level must be positive", 2)
	Utils:Assert(index >= 1, "index must be positive", 2)

	local err = setstack(level + 1, index, value)

	if err then
		error(err, 2)
	end
end

function Debug.debug.setupvalue(closure, index, value)
	Utils:Assert(typeof(closure) == "function" or typeof(closure) == "number", "invalid argument #1 to 'debug.getupvalue' (function or number expected, got " .. typeof(closure) .. ")", 2)
	Utils:Assert(typeof(index) == "number", "invalid argument #2 to 'debug.getupvalue' (number expected, got " .. typeof(index) .. ")", 2)
	Utils:Assert(index >= 1, "index must be positive", 2)

	local err = setupvalue(closure, index, value)

	if err then
		error(err, 2)
	end
end

return Debug
local Utils = load_module("core/utils")

local getthreadidentity = load_module("libraries/reflection/getthreadidentity")
local setthreadidentity = load_module("libraries/reflection/setthreadidentity")
local isscriptable = load_module("libraries/reflection/isscriptable")
local setscriptable = load_module("libraries/reflection/setscriptable")
local getfflag = load_module("libraries/reflection/getfflag")
local setfflag = load_module("libraries/reflection/setfflag")

local Bridge = load_module("core/bridge")

local Reflection = {}

function Reflection.getthreadidentity()
	local identity, err = getthreadidentity()

	if err then
		error(err, 2)
	end

	return identity
end


function Reflection.getidentity()
	local identity, err = getthreadidentity()

	if err then
		error(err, 2)
	end

	return identity
end

function Reflection.getthreadcontext()
	local identity, err = getthreadidentity()

	if err then
		error(err, 2)
	end

	return identity
end

function Reflection.setthreadidentity(identity)
	Utils:Assert(typeof(identity) == "number", "invalid argument #1 to 'setthreadidentity' (number expected, got " .. typeof(identity) .. ") ", 2)

	local err = setthreadidentity(identity)

	if err then
		error(err, 2)
	end
end

function Reflection.setidentity(identity)
	Utils:Assert(typeof(identity) == "number", "invalid argument #1 to 'setidentity' (number expected, got " .. typeof(identity) .. ") ", 2)

	local err = setthreadidentity(identity)

	if err then
		error(err, 2)
	end
end

function Reflection.setthreadcontext(identity)
	Utils:Assert(typeof(identity) == "number", "invalid argument #1 to 'setthreadcontext' (number expected, got " .. typeof(identity) .. ") ", 2)

	local err = setthreadidentity(identity)

	if err then
		error(err, 2)
	end
end

function Reflection.isscriptable(object, property)
	Utils:Assert(typeof(object) == "Instance", "invalid argument #1 to 'isscriptable' (Instance expected, got " .. typeof(object) .. ") ", 2)
	Utils:Assert(typeof(property) == "string", "invalid argument #2 to 'isscriptable' (string expected, got " .. typeof(property) .. ") ", 2)

	local scriptable, err = isscriptable(object, property)

	if err then
		error(err, 2)
	end

	return scriptable
end

function Reflection.setscriptable(object, property, state)
	Utils:Assert(typeof(object) == "Instance", "invalid argument #1 to 'setscriptable' (Instance expected, got " .. typeof(object) .. ") ", 2)
	Utils:Assert(typeof(property) == "string", "invalid argument #2 to 'setscriptable' (string expected, got " .. typeof(property) .. ") ", 2)
	Utils:Assert(typeof(state) == "boolean", "invalid argument #3 to 'setscriptable' (boolean expected, got " .. typeof(state) .. ") ", 2)

	local scriptable, err = setscriptable(object, property, state)

	if err then
		error(err, 2)
	end

	return scriptable
end

function Reflection.getfflag(fflag)
	Utils:Assert(typeof(fflag) == "string", "invalid argument #1 to 'getfflag' (string expected, got " .. typeof(fflag) .. ") ", 2)

	local value, err = getfflag(fflag)

	if err then
		error(err, 2)
	end

	return value
end

function Reflection.setfflag(fflag, value)
	Utils:Assert(typeof(fflag) == "string", "invalid argument #1 to 'setfflag' (string expected, got " .. typeof(fflag) .. ") ", 2)
	Utils:Assert(typeof(value) == "string", "invalid argument #2 to 'setfflag' (string expected, got " .. typeof(value) .. ") ", 2)

	local err = setfflag(fflag, value)

	if err then
		error(err, 2)
	end
end

function Reflection.test(object)
	local placeholder = table.create(1)
	local response, err = Bridge:SendAndReceive({
		["action"] = "test",
		["placeholder"] = tostring(placeholder):split(" ")[2]
	})

	if not response then
		error(err, 2)
	end

	if not response.success then
		error(response.message, 2)
	end

	print(placeholder[1])
	print(typeof(placeholder[1]))

end

return Reflection
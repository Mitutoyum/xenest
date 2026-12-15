local Utils = load_module("core/utils")

local cloneref = load_module("libraries/instance/cloneref")
local compareinstances = load_module("libraries/instance/compareinstances")
local getinstances = load_module("libraries/instance/getinstances")
local getnilinstances = load_module("libraries/instance/getnilinstances")

local Instance = {}

function Instance.cloneref(object)
	Utils:Assert(typeof(object) == "Instance", "invalid argument #1 to 'cloneref' (Instance expected, got " .. typeof(object) .. ")", 2)

	local ref, err = cloneref(object)

	if err then
		error(err, 2)
	end

	return ref
end

function Instance.compareinstances(object1, object2)
	Utils:Assert(typeof(object1) == "Instance", "invalid argument #1 to 'compareinstances' (Instance expected, got " .. typeof(object1) .. ")", 2)
	Utils:Assert(typeof(object2) == "Instance", "invalid argument #2 to 'compareinstances' (Instance expected, got " .. typeof(object2) .. ")", 2)

	local equal, err = compareinstances(object1, object2)

	if err then
		error(err, 2)
	end

	return equal
end

function Instance.getinstances()
	local instances, err = getinstances()

	if err then
		error(err, 2)
	end

	return instances
end

function Instance.getnilinstances()
	local nilinstances, err = getnilinstances()

	if err then
		error(err, 2)
	end

	return nilinstances
end

return Instance
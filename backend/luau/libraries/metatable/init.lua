local Utils = load_module("core/utils")

local isreadonly = load_module("libraries/metatable/isreadonly")
local setreadonly = load_module("libraries/metatable/setreadonly")
local getrawmetatable = load_module("libraries/metatable/getrawmetatable")
local setrawmetatable = load_module("libraries/metatable/setrawmetatable")
local getnamecallmethod = load_module("libraries/metatable/getnamecallmethod")

local Metatable = {}

function Metatable.isreadonly(table)
	Utils:Assert(typeof(table) == "table", "invalid argument #1 to 'isreadonly' (table expected, got " .. typeof(table) .. ")", 2)

    local readonly, err = isreadonly(table)

	if err then
		error(err, 2)
	end

	return readonly
end

function Metatable.setreadonly(table, state)
	Utils:Assert(typeof(table) == "table", "invalid argument #1 to 'setreadonly' (table expected, got " .. typeof(table) .. ")", 2)
	Utils:Assert(typeof(state) == "boolean", "invalid argument #2 to 'setreadonly' (boolean expected, got " .. typeof(state) .. ")", 2)

    local err = setreadonly(table, state)

	if err then
		error(err, 2)
	end
end

function Metatable.makereadonly(table)
	Utils:Assert(typeof(table) == "table", "invalid argument #1 to 'makereadonly' (table expected, got " .. typeof(table) .. ")", 2)

    local err = setreadonly(table, true)

	if err then
		error(err, 2)
	end
end

function Metatable.makewritable(table)
	Utils:Assert(typeof(table) == "table", "invalid argument #1 to 'makewritable' (table expected, got " .. typeof(table) .. ")", 2)

    local err = setreadonly(table, false)

	if err then
		error(err, 2)
	end
end

function Metatable.getrawmetatable(object)
    local metatable, err = getrawmetatable(object)

	if err then
		error(err, 2)
	end

	return metatable
end

function Metatable.setrawmetatable(object, metatable)
	Utils:Assert(typeof(metatable) == "table", "invalid argument #2 to 'setrawmetatable' (table expected, got " .. typeof(metatable) .. ")", 2)

    local object, err = setrawmetatable(object, metatable)

	if err then
		error(err, 2)
	end

	return object
end

function Metatable.getnamecallmethod()
    local namecall, err = getnamecallmethod()

	if err then
		error(err, 2)
	end

	return namecall
end

return Metatable
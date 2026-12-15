local Utils = load_module("core/utils")

local filtergc = load_module("libraries/environment/filtergc")
local getgc = load_module("libraries/environment/getgc")
local getgenv = load_module("libraries/environment/getgenv")
local getreg = load_module("libraries/environment/getreg")
local getrenv = load_module("libraries/environment/getrenv")

local Environment = {}

function Environment.getgenv()
	return getgenv()
end

function Environment.getgc(include_tables)
	if include_tables ~= nil then
		Utils:Assert(typeof(include_tables) == "boolean", "invalid argument #1 to 'getgc' (boolean expected, got " .. typeof(include_tables) .. ")", 2)
	end

	local gc, err = getgc(include_tables)

	if err then
		print("yes")
		error(err, 2)
	end

	return gc
end

-- function Environment.filtergc(filter_type, filter_options, return_one)
-- 	Utils:Assert(typeof(filter_type) == "string", "invalid argument #1 to 'filtergc' (string expected, got " .. typeof(filter_type) .. ")", 2)
-- 	Utils:Assert(typeof(filter_options) == "table", "invalid argument #2 to 'filtergc' (table expected, got " .. typeof(filter_options) .. ")", 2)

-- 	return_one = return_one or false

-- 	Utils:Assert(typeof(return_one) == "boolean", "invalid argument #3 to 'filtergc' (boolean expected, got " .. typeof(return_one) .. ")", 2)

-- 	filter_options.IgnoreExecutor = filter_options.IgnoreExecutor or true

-- 	local option_types = {
-- 		Name = "string",
-- 		Hash = "string",
-- 		IgnoreExecutor = "boolean",
-- 		Constants = "table",
-- 		Upvalues = "table",
-- 		Keys = "table",
-- 		Values = "table",
-- 		KeyValuePairs = "table",
-- 		Metatable = "table"
-- 	}

-- 	for option, expected_type in option_types do
-- 		local value = filter_options[option]

-- 		if value ~= nil then
-- 			local actual_type = typeof(value)

-- 			Utils:Assert(
-- 				actual_type == expected_type,
-- 				"invalid option '" .. option .. "' to 'filtergc' (" .. expected_type .. " expected, got " .. actual_type .. ")",
-- 				2
-- 			)
-- 		end
-- 	end


-- 	local gc, err = filtergc(filter_type, filter_options, return_one)

-- 	if err then
-- 		error(err, 2)
-- 	end

-- 	return gc
-- end

function Environment.getreg()
	local reg, err = getreg()

	if err then
		error(err, 2)
	end

	return reg
end

function Environment.getrenv()
	local renv, err = getrenv()

	if err then
		error(err, 2)
	end

	return renv
end

return Environment
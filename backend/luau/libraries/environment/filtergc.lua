local Bridge = load_module("core/bridge")

local getgc = load_module("libraries/environment/getgc")
local getupvalues = load_module("libraries/debug/getupvalues")
local getconstants = load_module("libraries/debug/getconstants")
local getfunctionhash = load_module("libraries/closure/getfunctionhash")
local getrawmetatable = load_module("libraries/metatable/getrawmetatable")
local isexecutorclosure = load_module("libraries/closure/isexecutorclosure")

-- local function Serialize(value)
--     local value_type = typeof(value)

--     if value_type == "string" or value_type == "number" or value_type == "boolean" then
--         return value
--     end

--     return {
--         type = value_type,
--         address = tostring(value):split(" ")[2]
--     }
-- end

-- local function filtergc(filter_type, filter_options, return_one)
-- 	local serialized_options = {}

-- 	local exclude_list = {
-- 		tostring(filter_options):split(" ")[2],
-- 		tostring(serialized_options):split(" ")[2]
-- 	}

-- 	for key, value in filter_options do
-- 		if typeof(value) == "table" then
-- 			table.insert(exclude, tostring(value):split(" ")[2])
-- 		end
-- 	end

-- 	if filter_type == "table" then
-- 		if filter_options.Keys then
-- 			local keys = {}

-- 			for _, key in filter_options.Keys do
-- 				table.insert(keys, Serialize(key))
-- 			end

-- 			table.insert(exclude, tostring(keys):split(" ")[2])
-- 			serialized_options.Keys = keys
-- 		end

-- 		if filter_options.Values then
-- 			local values = {}

-- 			for _, value in filter_options.Values do
-- 				table.insert(values, Serialize(value))
-- 			end

-- 			table.insert(exclude, tostring(values):split(" ")[2])
-- 			serialized_options.Values = values
-- 		end

-- 		if filter_options.KeyValuePairs then
-- 			local pairs = {}

-- 			for key, value in filter_options.KeyValuePairs do
-- 				local pair = {
-- 					Serialize(key),
-- 					Serialize(value)
-- 				}

-- 				table.insert(pairs, pair)
-- 				table.insert(exclude, tostring(pair):split(" ")[2])
-- 			end

-- 			table.insert(exclude, tostring(pairs):split(" ")[2])
-- 			serialized_options.KeyValuePairs = pairs
-- 		end

-- 		if filter_options.Metatable then
--             if typeof(filter_options.Metatable) ~= "table" then
--                 return nil, "invalid Metatable option (table expected, got " .. typeof(filter_options.Metatable) .. ")"
--             end

-- 			serialized_options.Metatable = tostring(filter_options.Metatable):split(" ")[2]
-- 		end
-- 	elseif filter_type == "function" then
-- 		if filter_options.Upvalues then
-- 			local upvalues = {}

-- 			for _, value in filter_options.Upvalues do
-- 				table.insert(upvalues, Serialize(value))
-- 			end

-- 			table.insert(exclude, tostring(upvalues):split(" ")[2])
-- 			serialized_options.Upvalues = upvalues
-- 		end

-- 		if filter_options.Constants then
-- 			local constants = {}

-- 			for _, value in filter_options.Constants do
-- 				table.insert(constants, Serialize(value))
-- 			end

-- 			table.insert(exclude, tostring(constants):split(" ")[2])
-- 			serialized_options.Constants = constants
-- 		end

-- 		serialized_options.Hash = filter_options.Hash

-- 		if filter_options.IgnoreExecutor == nil then
-- 			serialized_options.IgnoreExecutor = true
-- 		else
--             if typeof(filter_options.IgnoreExecutor) ~= "boolean" then
--                 return nil, "invalid IgnoreExecutor option (boolean expected, got " .. typeof(filter_options.IgnoreExecutor) .. ")"
--             end

-- 			serialized_options.IgnoreExecutor = filter_options.IgnoreExecutor
-- 		end
-- 	end

-- 	local stream = Bridge:CreateStream()

-- 	stream:Send({
-- 		["action"] = "filtergc",
-- 		["thread"] = tostring(coroutine.running()):split(" ")[2],
-- 		["filter_type"] = filter_type,
-- 		["filter_options"] = serialized_options,
-- 		["return_one"] = return_one,
-- 		["exclude"] = exclude
-- 	})

-- 	local response, err = stream:Receive()

-- 	if not response then
-- 		return nil, err
-- 	end

-- 	if response.size == 0 then
-- 		Bridge:CloseStream(stream)
		
-- 		if return_one then
-- 			return nil
-- 		end

-- 		return {}
-- 	end

-- 	local gc = table.create(response.size)

-- 	stream:Send({
-- 		["placeholder"] = tostring(gc):split(" ")[2]
-- 	})

-- 	local success, err = stream:Wait()
-- 	Bridge:CloseStream(stream)

-- 	if not success then
-- 		return nil, err
-- 	end

-- 	if return_one then
-- 		return gc[1]
-- 	end

-- 	return gc
-- end

local function filtergc(filter_type, filter_options, return_one)
    local stream = Bridge:CreateStream()

	stream:Send({
		["action"] = "filtergc",
		["thread"] = tostring(coroutine.running()):split(" ")[2],
		["filter_type"] = filter_type
	})

	local response, err = stream:Receive()

	if not response then
		Bridge:CloseStream(stream)
        return nil, err
	end

	if not response.success then
		Bridge:CloseStream(stream)
		return nil, response.message
	end

	if response.size == 0 then
        Bridge:CloseStream(stream)
        if return_one then
            return nil
        end
    
		return {}
	end

	local gc = table.create(response.size)

	stream:Send({
		["placeholder"] = tostring(gc):split(" ")[2]
	})

    local success, err = stream:Wait()

    Bridge:CloseStream(stream)

	if not success then
		return nil, err
	end

    if err then
        return nil, err
    end

    for i, v in pairs(gc) do
        print(debug.info(v, "n"))
    end

    print(debug.info(gc[591], "n"))

    local matches = {}

    for _, gco in pairs(gc) do
        task.wait(0.5)
        if typeof(gco) ~= filter_type then
            continue
        end

        if typeof(gco) == "function" then
            if filter_options.Name then
                local name = debug.info(gco, "n")

                if name ~= filter_options.Name then
                    continue
                end
            end

    --         if filter_options.IgnoreExecutor then
    --             local is_executor = isexecutorclosure(gco)

    --             if is_executor then
    --                 continue
    --             end
    --         end

    --         if filter_options.Hash then
    --             local hash = getfunctionhash(gco)

    --             if hash ~= filter_options.Hash then
    --                 continue
    --             end
    --         end

    --         if filter_options.Constants then
    --             local constants = getconstants(gco)

    --             if not constants then
    --                 continue
    --             end

    --             local found = true

    --             for _, constant in constants do
    --                 if not table.find(filer_options.Constants, constant) then
    --                     found = false
    --                     break
    --                 end
    --             end

    --             if not found then
    --                 continue
    --             end
    --         end

    --         if filter_options.Upvalues then
    --             local upvalues = getupvalues(gco)

    --             if not upvalues then
    --                 continue
    --             end

    --             local found = true

    --             for _, upvalue in upvalues do
    --                 if not table.find(filer_options.Upvalues, upvalue) then
    --                     found = false
    --                     break
    --                 end
    --             end

    --             if not found then
    --                 continue
    --             end
            -- end
        elseif typeof(gco) == "table" then
    --         if filter_options.Keys then
    --             local found = true

    --             for _, key in filter_options.Keys do
    --                 if not rawget(gco, key) then
    --                     found = false
    --                     break
    --                 end
    --             end

    --             if not found then
    --                 continue
    --             end
    --         end

    --         if filter_options.Values then
    --             local found = true

    --             for _, value in filter_options.Values do
    --                 if not table.find(filer_options.Values, value) then
    --                     found = false
    --                     break
    --                 end
    --             end

    --             if not found then
    --                 continue
    --             end
    --         end

    --         if filter_options.KeyValuePairs then
    --             local found = true

    --             for key, value in pairs(filter_options.KeyValuePairs) do
    --                 if rawget(gco, key) ~= value then
    --                     found = false
    --                     break
    --                 end
    --             end

    --             if not found then
    --                 continue
    --             end
    --         end

    --         if filter_options.Metatable then
    --             local metatable = getrawmetatable(gco)
                
    --             if metatable ~= filter_options.Metatable then
    --                 continue
    --             end
    --         end
        end

        if return_one then
            return gco
        end

        table.insert(matches, gco)
    end

    return matches
end

return filtergc
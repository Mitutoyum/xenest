local Utils = load_module("core/utils")

local invalidate = load_module("libraries/cache/invalidate")
local iscached = load_module("libraries/cache/iscached")
local replace = load_module("libraries/cache/replace")

local Cache = {}
Cache.cache = {}

function Cache.cache.invalidate(object)
    Utils:Assert(typeof(object) == "Instance", "invalid argument #1 to 'cache.invalidate' (Instance expected, got " .. typeof(index) .. ")", 2)

    local err = invalidate(object)

    if err then
        error(err, 2)
    end
end

function Cache.cache.iscached(object)
    Utils:Assert(typeof(object) == "Instance", "invalid argument #1 to 'cache.iscached' (Instance expected, got " .. typeof(index) .. ")", 2)

    local is_cached, err = iscached(object)

    if err then
        error(err, 2)
    end

    return is_cached
end

function Cache.cache.replace(object1, object2)
    Utils:Assert(typeof(object1) == "Instance", "invalid argument #1 to 'cache.replace' (Instance expected, got " .. typeof(index) .. ")", 2)
    Utils:Assert(typeof(object2) == "Instance", "invalid argument #2 to 'cache.replace' (Instance expected, got " .. typeof(index) .. ")", 2)

    local err = replace(object1, object2)

    if err then
        error(err, 2)
    end
end

return Cache
local getrawmetatable = load_module("libraries/metatable/getrawmetatable")
local setreadonly = load_module("libraries/metatable/setreadonly")
local hookfunction = load_module("libraries/closure/hookfunction")

local function hookmetamethod(object, metamethod_name, hook)
    local mt, err = getrawmetatable(object)

    if err then
        return nil, err
    end
    
    local metamethod = mt[metamethod_name]

    if not metamethod or typeof(metamethod) ~= "function" then
        return nil, "invalid metamethod"
    end

    local err = setreadonly(mt, false)
    
    if err then
        return nil, err
    end

    mt[metamethod_name] = hook -- we cant use hookfunction here due to metamethods being C closures and hookfunction doesnt support C pairs yet

    setreadonly(mt, true)

    return metamethod
end

return hookmetamethod
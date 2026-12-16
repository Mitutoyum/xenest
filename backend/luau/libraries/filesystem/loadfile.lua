local readfile = load_module("libraries/filesystem/readfile")
local loadstring = load_module("libraries/closure/loadstring")

local function loadfile(path)
    local content, err = readfile(path)

    if err then
        return nil, err, true
    end

    return loadstring(content)
end

return loadfile
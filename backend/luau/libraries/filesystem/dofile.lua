local loadfile = load_module("libraries/filesystem/loadfile")

local function dofile(path)
    local chunk, err, is_sys_err = load_file(path)

    if err then
        return err
    end

    task.spawn(chunk)
end

return dofile
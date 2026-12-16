local Utils = load_module("core/utils")

local appendfile = load_module("libraries/filesystem/appendfile")
local delfile = load_module("libraries/filesystem/delfile")
local delfolder = load_module("libraries/filesystem/delfolder")
local isfile = load_module("libraries/filesystem/isfile")
local isfolder = load_module("libraries/filesystem/isfolder")
local listfiles = load_module("libraries/filesystem/listfiles")
local loadfile = load_module("libraries/filesystem/loadfile")
local makefolder = load_module("libraries/filesystem/makefolder")
local readfile = load_module("libraries/filesystem/readfile")
local writefile = load_module("libraries/filesystem/writefile")
local dofile = load_module("libraries/filesystem/dofile")

local Filesystem = {}

function Filesystem.appendfile(path, content)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'appendfile' (string expected, got " .. typeof(path) .. ")", 2)
	Utils:Assert(typeof(content) == "string", "invalid argument #2 to 'appendfile' (string expected, got " .. typeof(content) .. ")", 2)

	local err = appendfile(path, content)

	if err then
		error(err, 2)
	end
end

function Filesystem.delfile(path)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'delfile' (string expected, got " .. typeof(path) .. ")", 2)

	local err = delfile(path)

	if err then
		error(err, 2)
	end
end

function Filesystem.delfolder(path)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'delfolder' (string expected, got " .. typeof(path) .. ")", 2)

	local err = delfolder(path)

	if err then
		error(err, 2)
	end
end

function Filesystem.getcustomasset(path)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'getcustomasset' (string expected, got " .. typeof(path) .. ")", 2)

end

function Filesystem.isfile(path)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'isfile' (string expected, got " .. typeof(path) .. ")", 2)

	local is_file, err = isfile(path)

	if err then
		error(err, 2)
	end

	return is_file
end

function Filesystem.isfolder(path)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'isfolder' (string expected, got " .. typeof(path) .. ")", 2)

	local is_folder, err = isfolder(path)

	if err then
		error(err, 2)
	end

	return is_folder
end

function Filesystem.listfiles(path)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'listfiles' (string expected, got " .. typeof(path) .. ")", 2)

	local files, err = listfiles(path)

	if err then
		error(err, 2)
	end

	return files
end

function Filesystem.loadfile(path)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'loadfile' (string expected, got " .. typeof(path) .. ")", 2)

	local chunk, err, is_sys_err = loadfile(path)

	if is_sys_err then
		error(err, 2)
	end

	return chunk, err
end

function Filesystem.makefolder(path)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'makefolder' (string expected, got " .. typeof(path) .. ")", 2)

	local err = makefolder(path)

	if err then
		error(err, 2)
	end
end

function Filesystem.readfile(path)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'readfile' (string expected, got " .. typeof(path) .. ")", 2)

	local content, err = readfile(path)

	if err then
		error(err, 2)
	end

	return content
end

function Filesystem.writefile(path, content)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'writefile' (string expected, got " .. typeof(path) .. ")", 2)
	Utils:Assert(typeof(content) == "string", "invalid argument #2 to 'writefile' (string expected, got " .. typeof(content) .. ")", 2)

	local err = writefile(path, content)

	if err then
		error(err, 2)
	end
end

function Filesystem.dofile(path)
	Utils:Assert(typeof(path) == "string", "invalid argument #1 to 'dofile' (string expected, got " .. typeof(path) .. ")", 2)

	local err = dofile(path)

	if err then
		error(err, 2)
	end
end


return Filesystem
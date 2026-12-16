local Bridge = load_module("core/bridge")

local getgc = load_module("libraries/environment/getgc")

local function getscripts()
	local gc, err = getgc()

    if err then
        return nil, err
    end

	local scripts = {}

	for _, gco in gc do
		if typeof(gco) ~= "Instance" then continue end

		if gco.ClassName == "Script" or gco.ClassName == "LocalScript" or gco.ClassName == "ModuleScript" then
			table.insert(scripts, gco)
		end
	end

	return scripts
end

return getscripts
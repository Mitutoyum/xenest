local loaded_modules = {}

local function load_module(module_name)
	if loaded_modules[module_name] then
		return loaded_modules[module_name]
	end

	local nodes = module_name:split("/")
	local load = modules

	for _, node in nodes do
		load = load[node]
		if not load then
			error("failed to find module: " .. module_name, 2)
		end
	end

	local result

	if typeof(load) == "function" then
		result = load(load_module)
	elseif typeof(load) == "table" then
		local init = load.init

        if typeof(init) == "function" then
            result = init(load_module)
        else
            result = {}

            for name, child in pairs(load) do
                if name == "init" then continue end

				result[name] = load_module(module_name .. "/" .. name)
            end
        end
	else
		error("invalid module type (function or table expected, got "..typeof(load)..")", 2)
	end

	loaded_modules[module_name] = result
	return result
end

local function bootstrap()
	local Bridge = load_module("core/bridge")
	local Sandbox = load_module("core/sandbox")
	local ErrorHandler = load_module("core/error_handler")

	if not Bridge:Initialize() then
		return
	end

	Sandbox:Initialize()
	ErrorHandler:Initialize()
end

bootstrap()
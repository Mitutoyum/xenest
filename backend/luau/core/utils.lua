local CorePackages = game:GetService("CorePackages")
local HttpService = game:GetService("HttpService")
local Container = load_module("core/container")

local Utils = {}

function Utils:Assert(condition, message, level)
	if not condition then
		error(message or "assertion failed!", (level or 1) + 1)
	end

	return condition
end

function Utils:RecursiveFind(t, target)
    for key, value in pairs(t) do
        if value == target then
            return key
        end

        if type(value) == "table" then
            local found = self:RecursiveFind(value, target)

            if found ~= nil then
                return found
            end
        end
    end

    return nil
end

function Utils:FindFirstChildFromPath(path)
    local current = game

    for name in string.gmatch(path, "[^.]+") do
        if name ~= "game" then
            current = current:FindFirstChild(name)

            if not current then
                return nil
            end
        end
    end

    return current
end

function Utils:GetRandomString(length)
	local characters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
	local result = ""

	for i = 1, length do
		local index = math.random(1, #characters)
		result ..= characters:sub(index, index)
	end

	return result
end

function Utils:GetRandomModule()
	local children = CorePackages.Packages:GetChildren()
	local module = nil

	while not module or module.ClassName ~= "ModuleScript" do
		module = children[math.random(#children)]
	end

	return module:Clone()
end

return Utils
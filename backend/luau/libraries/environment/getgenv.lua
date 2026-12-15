local Sandbox = load_module("core/sandbox")

local function getgenv()
	return Sandbox.environment
end

return getgenv
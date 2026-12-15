local CoreGui = game:GetService("CoreGui")

local ErrorHandler = {}

local MODULE = "CoreGui.RobloxGui.Modules.PlayerList.PlayerListManager"
local ERROR_PREFIX = "[Roblox][" .. MODULE .. "]"
local STACK_MODULE = "Script '" .. MODULE .. "'"

local function OnDescendantAdded(descendant)
	if descendant.ClassName ~= "Frame" or descendant.Parent.Name ~= "ClientLog" or descendant.Name == "WindowingPadding" then
		return
	end

	local msg = descendant:FindFirstChild("msg")
	if not msg then
		return
	end

	local lines = {}

	for _, line in ipairs(string.split(msg.Text, "\n")) do
		if line:find(STACK_MODULE, 1, true) then
			continue
		end

		local s, e = line:find(ERROR_PREFIX, 1, true)
		if s then
			local rest = line:sub(e + 1):gsub("^%s+", "")

			if rest:sub(1, 1) == "|" then
				rest = rest:sub(2)
			else
				rest = (rest:gsub("^(.-)|:", "[string '%1']:"))
			end

			line = line:sub(1, s - 1) .. rest
		else
			line = line:gsub("Script '|([^']*)'", "Script '%1'")
			line = line:gsub("Script '([^']*)|'", "Script [string '%1']")
		end

		table.insert(lines, line)
	end

	msg.Text = table.concat(lines, "\n")
end

function ErrorHandler.Initialize()
	while task.wait(0.1) do
		local DevConsoleMaster = CoreGui:FindFirstChild("DevConsoleMaster")

		if not DevConsoleMaster then
			continue
		end

		local DevConsoleWindow = DevConsoleMaster:FindFirstChild("DevConsoleWindow")

		if not DevConsoleWindow then
			continue
		end

		local DevConsoleUI = DevConsoleWindow:FindFirstChild("DevConsoleUI")

		if not DevConsoleUI then
			continue
		end

		DevConsoleUI.DescendantAdded:Connect(OnDescendantAdded)
		break;
	end
end

return ErrorHandler
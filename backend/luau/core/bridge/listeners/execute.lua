local Sandbox = load_module("core/sandbox")
local Utils = load_module("core/utils")

local function execute(Bridge, data)
	if data.type ~= "stream" or not data.id then return end

	local stream = Bridge:CreateStream(data.id)

	if not data.amount then
		stream:Send({
			["message"] = "missing required fields",
			["success"] = false
		})

		stream:Close()
		return
	end
	
	local modules = {}

	for i = 0, data.amount - 1 do
		local module = Utils:GetRandomModule()
		module.Name = Utils:GetRandomString(8)
		table.insert(modules, module)
	end

	stream:Send({
		["modules"] = tostring(modules):split(" ")[2]
	})

	if not stream:Receive() then
		stream:Close()
		return
	end

	local loads = {}

	for _, module in pairs(modules) do
		local load = require(module)

		if typeof(load) == "function" then
			table.insert(loads, load)
		end
	end

	stream:Notify()
	stream:Wait()

	for _, module in pairs(modules) do
		module:Destroy()
	end

	for _, load in pairs(loads) do
		if typeof(load) == "function" then
			-- local thread = coroutine.create(load)

			-- Bridge:SendAndReceive({
			-- 	["action"] = "setthreadidentity",
			-- 	["identity"] = 8,
			-- 	["thread"] = tostring(thread):split(" ")[2]
			-- })

			local thread = Sandbox:Apply(load)

			task.spawn(thread)
		end
	end
	
	stream:Close()
end

return {
	["execute"] = execute
}
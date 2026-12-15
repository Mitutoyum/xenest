local Container = load_module("core/container")

local function get_storage(Bridge, data)
	if not data.id then return end

	local response = {}
	response.type = "response"
	response.id = data.id

	response.storage = tostring({ Container.storage }):split(" ")[2]
	response.success = true
	Bridge:Send(response)
end

return {
	["get_storage"] = get_storage
}
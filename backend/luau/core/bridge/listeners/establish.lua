local Context = load_module("core/context")

local function establish(Bridge, data)
	local response = {}
	response.type = "response"

	if not data.process_id or not data.executor_name or not data.executor_version then
		response.message = "missing required fields"
		response.success = false
	else
		Context.PROCESS_ID = data.process_id
		Context.EXECUTOR_NAME = data.executor_name
		Context.EXECUTOR_VERSION = data.executor_version
		Context.USER_AGENT = data.user_agent

		Bridge.established = true
		
		response.success = true
	end

	if data.id then 
		response.id = data.id
		return Bridge:Send(response)
	end

end

return {
	["establish"] = establish
}
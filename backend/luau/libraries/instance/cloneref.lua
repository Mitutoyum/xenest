local CollectionService = game:GetService("CollectionService")

local Bridge = load_module("core/bridge")
local Utils = load_module("core/utils")

local function trigger_pushinstance(object)
	coroutine.resume(coroutine.create(function()
		local bindable = Instance.new("BindableFunction")

		bindable.OnInvoke = function(value)
			return value
		end
	
		bindable:Invoke(object)

		bindable:Destroy()
	end))
end

local function cloneref(object)
    local placeholder = table.create(1)

	local response, err = Bridge:SendAndReceive({
		["action"] = "get_pushtable",
		["thread"] = tostring(coroutine.running()):split(" ")[2],
		["placeholder"] = tostring(placeholder):split(" ")[2],
	})

	if not response then
		return err
	end

	if not response.success then
		return response.message
	end
	
	if not placeholder[1] or typeof(placeholder) ~= "table" then
		return "invalid push table"
	end

	local pushtable = placeholder[1]

	local cache

	for i, v in pairs(pushtable) do
		if v == object then
			cache = i
			pushtable[i] = nil
			break
		end
	end

	if not cache then
		return nil, "failed to find object in push table"
	end

	trigger_pushinstance(object)

	local ref = pushtable[cache]

	pushtable[cache] = object

	if not ref then
		return nil, "failed to trigger pushinstance"
	end

	return ref
end

return cloneref
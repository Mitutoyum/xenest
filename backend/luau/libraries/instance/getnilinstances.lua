local Bridge = load_module("core/bridge")

local getinstances = load_module("libraries/instance/getinstances")

local function getnilinstances()
    local instances, err = getinstances()

    if not instances then
        return nil, err
    end

	local nilinstances = {}

	for _, instance in pairs(instances) do
		if typeof(instance) == "Instance" and instance.Parent == nil then
			table.insert(nilinstances, instance)
		end
	end

	return nilinstances
end

return getnilinstances
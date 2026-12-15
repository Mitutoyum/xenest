local Bridge = load_module("core/bridge")

local function hookfunction(target, hook) -- non perfect hookfunction
	local stream = Bridge:CreateStream()

	stream:Send({
		["action"] = "hookfunction",
		["target"] = tostring(target):split(" ")[2],
		["hook"] = tostring(hook):split(" ")[2],
	})

	local response, err = stream:Receive()

	if not response then
		Bridge:CloseStream(stream)
		return nil, err
	end

	if not response.success then
		Bridge:CloseStream(stream)
		return nil, response.message
	end

	local pair = response.pair

	if pair == "L->L" then
		local clone = function() end

		stream:Send({
			["clone"] = tostring(clone):split(" ")[2]
		})

		local success, err = stream:Wait()

		Bridge:CloseStream(stream)
		
		if not success then
			return nil, err
		end

		return clone
	elseif pair == "L->C" then
		local placeholder = table.create(1)

		stream:Send({
			["thread"] = tostring(coroutine.running()):split(" ")[2],
			["placeholder"] = tostring(placeholder):split(" ")[2]
		})

		local success, err = stream:Wait()

		if not success then
			Bridge:CloseStream(stream)
			return nil, err
		end

		local gt = placeholder[1]
		local clone = function() end
		local wrapper = function(...) callback(...) end

		do
			local env = { callback = hook }

			setmetatable(env, {
				__index = gt
			})

			setfenv(wrapper, env)
		end

		stream:Send({
			["clone"] = tostring(clone):split(" ")[2],
			["wrapper"] = tostring(wrapper):split(" ")[2]
		})

		local success, err = stream:Wait()

		Bridge:CloseStream(stream)

		if not success then
			return nil, err
		end

		return clone
	end

	Bridge:CloseStream(stream)
end

return hookfunction
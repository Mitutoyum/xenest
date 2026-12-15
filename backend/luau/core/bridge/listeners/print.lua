local Utils = load_module("core/utils")

--[[
LEVELS:
0 - print
1 - info
2 - warn
3 - error
]]

--[[Bridge:RegisterListener("print", function(data)
	local content = data.content or nil
	local level = data.level or 0

	if level == 0 then
		print(content)
	elseif level == 1 then
		-- todo
	elseif level == 2 then
		warn(content)
	elseif level == 3 then
		task.spawn(error, content, 1)
	end
end)]]

return {
	["print"] = function(Bridge, data)
		local content = data.content or nil
		local level = data.level or 0

		if level == 0 then
			print(content)
		elseif level == 1 then
			-- todo
		elseif level == 2 then
			warn(content)
		elseif level == 3 then
			task.spawn(error, content, 1)
		end
	end
}
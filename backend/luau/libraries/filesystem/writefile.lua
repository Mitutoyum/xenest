local Bridge = load_module("core/bridge")

local function writefile(path, content)
	local response, err = Bridge:SendAndReceive({
		["action"] = "writefile",
		["path"] = path,
		["content"] = tostring({ content }):split(" ")[2]
	})

	if not response then
		return err
	end

	if not response.success then
		return response.message
	end
end

return writefile
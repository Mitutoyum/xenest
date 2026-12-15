local msgpack = load_module("third_party/msgpack")

local ref = {}

local function pushinstance(Bridge, data)
	if not data.id then return end

	local stream = Bridge:CreateStream(data.id)

	if not data.amount or data.insert_to_pushtable == nil then
		stream:Send({
			["message"] = "missing required fields",
			["success"] = false
		})

		Bridge:CloseStream(stream)
		return
	end

	-- local userdatas = {}

	-- for i = 1, data.amount do
	-- 	local userdata = newproxy()
	-- 	table.insert(userdatas, tostring(userdata):split(" ")[2])
	-- end

	print(data.amount)
	

	local userdatas = table.create(data.amount)

	for i = 1, data.amount do
		userdatas[i] = newproxy()
	end

	ref[1] = userdatas

	print(#userdatas)


	local placeholder = table.create(2)

	-- stream:Send({
	-- 	["buffer"] = tostring(buffer.fromstring(msgpack.encode(userdatas))):split(" ")[2],
	-- 	["placeholder"] = tostring(placeholder):split(" ")[2]
	-- })

	stream:Send({
		["userdatas"] = tostring(userdatas):split(" ")[2],
		["placeholder"] = tostring(placeholder):split(" ")[2]
	})

	-- while true do
	-- 	local response, err = stream:Receive()

	-- 	print("hello")

    --     if not response then
	-- 		print("no")
    --         Bridge:CloseStream(stream)
    --         error(err, 2)
    --     end

	-- 	print("yes")
	-- 	print(response.invalid_userdatas)
	-- 	if response.invalid_userdatas == 0 then
	-- 		break
	-- 	end



	-- 	local replacements = {}

	-- 	for i = 1, response.invalid_userdatas do
	-- 		local userdata = newproxy()
	-- 		table.insert(replacements, tostring(userdata):split(" ")[2])
	-- 	end

	-- 	stream:Send({
	-- 		["buffer"] = tostring(buffer.fromstring(msgpack.encode(replacements))):split(" ")[2],
	-- 	})
	-- end

	local success, err = stream:Wait()

	if not success then
		Bridge:CloseStream(stream)
		error(err, 2)
	end

	local metatable = placeholder[1]["Instance"]

	if not metatable then
		stream:Send({
			["message"] = "instance metatable not found",
			["success"] = false
		})
		Bridge:CloseStream(stream)
		return
	end

	if data.insert_to_pushtable then
		for i = 1, data.amount do
			placeholder[2][data.id .. "_" .. i] = 1
		end
	end

	stream:Send({
		["metatable"] = tostring(metatable):split(" ")[2],
		["success"] = true
	})

	Bridge:CloseStream(stream)
end

return {
	["pushinstance"] = pushinstance
}
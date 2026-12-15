local EncodingService = game:GetService("EncodingService")

local function base64decode(data)
	return buffer.tostring(EncodingService:Base64Decode(buffer.fromstring(data)))
end

return base64decode
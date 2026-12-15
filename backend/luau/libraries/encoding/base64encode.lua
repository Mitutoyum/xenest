local EncodingService = game:GetService("EncodingService")

local function base64encode(data)
	return buffer.tostring(EncodingService:Base64Encode(buffer.fromstring(data)))
end

return base64encode
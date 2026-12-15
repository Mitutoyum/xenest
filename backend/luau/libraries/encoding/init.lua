local base64encode = load_module("libraries/encoding/base64encode")
local base64decode = load_module("libraries/encoding/base64decode")

local Encoding = {}
Encoding.base64 = {}

function Encoding.base64.encode(data)
	return base64encode(data)
end
 
function Encoding.base64.decode(data)
	return base64decode(data)
end

function Encoding.base64encode(data)
	return base64encode(data)
end
 
function Encoding.base64decode(data)
	return base64decode(data)
end

function Encoding.base64_encode(data)
	return base64encode(data)
end
 
function Encoding.base64_decode(data)
	return base64decode(data)
end

return Encoding
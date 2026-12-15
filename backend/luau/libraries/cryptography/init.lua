local base64encode = load_module("libraries/encoding/base64encode")
local base64decode = load_module("libraries/encoding/base64decode")

local Cryptography = {}
Cryptography.crypt = {}
Cryptography.crypt.base64 = {}

function Cryptography.crypt.base64.encode(data)
	return base64encode(data)
end
 
function Cryptography.crypt.base64.decode(data)
	return base64decode(data)
end

function Cryptography.crypt.base64encode(data)
	return base64encode(data)
end
 
function Cryptography.crypt.base64decode(data)
	return base64decode(data)
end

function Cryptography.crypt.base64_encode(data)
	return base64encode(data)
end
 
function Cryptography.crypt.base64_decode(data)
	return base64decode(data)
end

return Cryptography
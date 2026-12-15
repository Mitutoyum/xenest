local lz4 = load_module("third_party/lz4")

local Compression = {}
Compression.lz4 = {}

function Compression.lz4compress(...)
    return lz4.compress(...) 
end

function Compression.lz4decompress(...)
    return lz4.decompress(...) 
end

function Compression.lz4.compress(...)
    return lz4.compress(...) 
end

function Compression.lz4.decompress(...)
    return lz4.decompress(...) 
end

return Compression
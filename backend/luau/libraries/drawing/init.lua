local drawinglib = load_module("third_party/drawinglib")
local Drawing = {}

Drawing.Drawing = drawinglib.Drawing

for name, f in drawinglib.functions do
	Drawing[name] = f
end

return Drawing
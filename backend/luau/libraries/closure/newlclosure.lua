local function newlclosure(closure)
	local function wrapper(...)
		return closure(...)
	end

	return wrapper
end

return newlclosure
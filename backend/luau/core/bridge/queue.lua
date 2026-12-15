local Queue = {}
Queue.__index = Queue

function Queue.new()
	local self = setmetatable({}, Queue)

	self.data = {}
	self.read = 1
	self.write = 1

	return self
end

function Queue:push(value)
	self.data[self.write] = value
	self.write += 1
end

function Queue:pop()
	if self.read >= self.write then
		return nil
	end
	
	local value = self.data[self.read]
	self.data[self.read] = nil
	self.read += 1

	return value
end

function Queue:size()
	return self.write - self.read
end

return Queue
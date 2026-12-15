local Context = load_module("core/context")
local Utils = load_module("core/utils")

local request = load_module("libraries/miscellaneous/request")
local queue_on_teleport = load_module("libraries/miscellaneous/queue_on_teleport")

local Miscellaneous = {}
Miscellaneous.http = {}

function Miscellaneous.request(options)
	Utils:Assert(typeof(options) == "table", "invalid argument #1 to 'request' (table expected, got " .. typeof(options) .. ") ", 2)
	Utils:Assert(typeof(options.Url) == "string", "invalid option 'Url' for argument #1 to 'request' (string expected, got " .. typeof(options.Url) .. ") ", 2)
	Utils:Assert(typeof(options.Method) == "string", "invalid option 'Method' for argument #1 to 'request' (string expected, got " .. typeof(options.Method) .. ") ", 2)
	
	if options.Header then
		Utils:Assert(typeof(options.Headers) == "table", "invalid option 'Headers' for argument #1 to 'request' (table expected, got " .. typeof(options.Headers) .. ") ", 2)
	end

	Utils:Assert(table.find({"GET", "POST", "PUT", "PATCH", "DELETE", "HEAD", "OPTIONS"}, options.Method), "invalid http method" .. options.Method .. "') ", 2)

	if table.find({"GET", "HEAD", "OPTIONS"}, options.Method) then
		Utils:Assert(not options.Body, "method '" .. options.Method .. "' does not allow a body", 2)
	end

	if table.find({"POST", "PUT", "PATCH"}, options.Method) then
		Utils:Assert(options.Body, "method '" .. options.Method .. "' requires a body", 2)
	end

	if options.Body then
		Utils:Assert(typeof(options.Body) == "string", "invalid option 'Body' for argument #1 to 'request' (string expected, got " .. typeof(options.Body) .. ") ", 2)
	end

	local response, err = request(options)

	if err then
		error(err, 2)
	end

	return response
end

function Miscellaneous.http.request(options)
	Utils:Assert(typeof(options) == "table", "invalid argument #1 to 'http.request' (table expected, got " .. typeof(options) .. ") ", 2)
	Utils:Assert(typeof(options.Url) == "string", "invalid option 'Url' for argument #1 to 'http.request' (string expected, got " .. typeof(options.Url) .. ") ", 2)
	Utils:Assert(typeof(options.Method) == "string", "invalid option 'Method' for argument #1 to 'http.request' (string expected, got " .. typeof(options.Method) .. ") ", 2)
	options.Headers = options.Headers or {}
	Utils:Assert(typeof(options.Headers) == "table", "invalid option 'Headers' for argument #1 to 'http.request' (table expected, got " .. typeof(options.Headers) .. ") ", 2)

	Utils:Assert(table.find({"GET", "POST", "PUT", "PATCH", "DELETE", "HEAD", "OPTIONS"}, options.Method), "invalid http method" .. options.Method .. "') ", 2)

	if table.find({"GET", "HEAD", "OPTIONS"}, options.Method) then
		Utils:Assert(not options.Body, "method '" .. options.Method .. "' does not allow a body", 2)
	end

	if table.find({"POST", "PUT", "PATCH"}, options.Method) then
		Utils:Assert(options.Body, "method '" .. options.Method .. "' requires a body", 2)
	end

	if options.Body then
		Utils:Assert(typeof(options.Body) == "string", "invalid option 'Body' for argument #1 to 'http.request' (string expected, got " .. typeof(options.Body) .. ") ", 2)
	end

	local response, err = request(options)

	if err then
		error(err, 2)
	end

	return response
end

function Miscellaneous.http_request(options)
	Utils:Assert(typeof(options) == "table", "invalid argument #1 to 'http_request' (table expected, got " .. typeof(options) .. ") ", 2)
	Utils:Assert(typeof(options.Url) == "string", "invalid option 'Url' for argument #1 to 'http_request' (string expected, got " .. typeof(options.Url) .. ") ", 2)
	Utils:Assert(typeof(options.Method) == "string", "invalid option 'Method' for argument #1 to 'http_request' (string expected, got " .. typeof(options.Method) .. ") ", 2)
	options.Headers = options.Headers or {}
	Utils:Assert(typeof(options.Headers) == "table", "invalid option 'Headers' for argument #1 to 'http_request' (table expected, got " .. typeof(options.Headers) .. ") ", 2)

	Utils:Assert(table.find({"GET", "POST", "PUT", "PATCH", "DELETE", "HEAD", "OPTIONS"}, options.Method), "invalid http method" .. options.Method .. "') ", 2)

	if table.find({"GET", "HEAD", "OPTIONS"}, options.Method) then
		Utils:Assert(not options.Body, "method '" .. options.Method .. "' does not allow a body", 2)
	end

	if table.find({"POST", "PUT", "PATCH"}, options.Method) then
		Utils:Assert(options.Body, "method '" .. options.Method .. "' requires a body", 2)
	end

	if options.Body then
		Utils:Assert(typeof(options.Body) == "string", "invalid option 'Body' for argument #1 to 'http_request' (string expected, got " .. typeof(options.Body) .. ") ", 2)
	end

	local response, err = request(options)

	if err then
		error(err, 2)
	end

	return response
end

function Miscellaneous.queue_on_teleport(source)
	Utils:Assert(typeof(source) == "string", "invalid argument #1 to 'queue_on_teleport' (string expected, got " .. typeof(source) .. ") ", 2)

	local err = queue_on_teleport(source)

	if err then
		error(err, 2)
	end
end

function Miscellaneous.queueonteleport(source)
	Utils:Assert(typeof(source) == "string", "invalid argument #1 to 'queueonteleport' (string expected, got " .. typeof(source) .. ") ", 2)

	local err = queue_on_teleport(source)

	if err then
		error(err, 2)
	end
end

function Miscellaneous.identifyexecutor()
	return Context.EXECUTOR_NAME, Context.EXECUTOR_VERSION
end

function Miscellaneous.getexecutorname()
	return Context.EXECUTOR_NAME
end

function Miscellaneous.getexecutorversion()
	return Context.EXECUTOR_VERSION
end

return Miscellaneous
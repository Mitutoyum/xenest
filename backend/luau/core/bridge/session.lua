local Session = {}
Session.__index = Session

function Session.new(window_size, buffer_size)
    local self = setmetatable({}, Session)

    self.outgoing_buffers = {}
    self.outgoing_len = {}
    self.outgoing_seq = 0
    self.outgoing_ack = 0

    self.incoming_buffers = {}
    self.incoming_len = {}
    self.incoming_seq = 0
    self.incoming_ack = 0

    for i = 1, window_size do
        self.outgoing_buffers[i] = buffer.create(buffer_size)
        self.outgoing_len[i] = 0

        self.incoming_buffers[i] = buffer.create(buffer_size)
        self.incoming_len[i] = 0
    end

    return self
end

return Session
#pragma once

#include <vector>
#include <cstdint>


namespace Executor {
    struct Session {
        std::vector<uintptr_t> outgoing_buffers;
        std::vector<uintptr_t> outgoing_len;
        uintptr_t outgoing_seq;
        uintptr_t outgoing_ack;

        std::vector<uintptr_t> incoming_buffers;
        std::vector<uintptr_t> incoming_len;
        uintptr_t incoming_seq;
        uintptr_t incoming_ack;
    };
}
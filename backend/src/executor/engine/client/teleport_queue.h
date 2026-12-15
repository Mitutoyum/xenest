#pragma once

#include <mutex>
#include <vector>
#include <string>
#include <memory>
#include <expected>

#include <bytecoder/bytecoder.h>

namespace Executor { 
    class TeleportQueue {
    private:
        Bytecoder& bytecoder;

        std::vector<std::shared_ptr<std::expected<std::string, std::string>>> queue;
        mutable std::mutex mutex;
    public:
        TeleportQueue(Bytecoder& bytecoder);

        void Push(const std::string& source);
        std::vector<std::shared_ptr<std::expected<std::string, std::string>>> All() const;
    };
}
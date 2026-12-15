#include "stream.h"
#include "bridge.h"

#include "services/logger.h"

namespace Executor {
    Stream::Stream(std::string id, Bridge& bridge, const Logger& logger) : id(id), bridge(bridge), logger(logger) {}

    void Stream::Send(Message& message) {
        message.Set("type", "stream");
        message.Set("id", id);

        bridge.Send(message);
    }

    void Stream::Notify() { 
        Message message;
        Send(message);
    }

    std::expected<Message, std::string> Stream::Receive(std::chrono::steady_clock::duration timeout) {
        std::unique_lock lock(mutex);

        if (!cv.wait_for(lock, timeout, [&]() {
            return !queue.empty() || is_closed;
        })) {
            return std::unexpected("timeout waiting for response");
        }

        if (is_closed) {
            return std::unexpected("stream is closed");
        }
    
        Message message = std::move(queue.front());

        queue.pop();
        return message;
    }

    bool Stream::Wait(std::chrono::steady_clock::duration timeout) {
        std::unique_lock lock(mutex);

        if (!cv.wait_for(lock, timeout, [&]() {
            return !queue.empty() || is_closed;
        })) {
            return false;
        }


        if (is_closed) {
            return true;
        }

        queue.pop();
        return true;
    }

    void Stream::Push(Message message) {
        {
            std::lock_guard lock(mutex);

            if (is_closed)
                return;

            queue.push(std::move(message));
        }

        cv.notify_one();
    }

    void Stream::Close() {
        {
            std::lock_guard lock(mutex);
            is_closed = true;
        }

        cv.notify_all();
    }

    bool Stream::IsClosed() {
        std::lock_guard lock(mutex);
        return is_closed;
    }

    const std::string& Stream::Id() const {
        return id;
    }
}
#include "logger.h"

#include <mutex>
#include <string>

namespace Executor {
    void Logger::SetCallback(LogCallback callback) {
        std::lock_guard lock(mutex);

        this->callback = callback;
    }

    void Logger::Log(LogLevel level, const std::string& message) const {
        LogCallback callback;

        {
            std::lock_guard lock(mutex);

            callback = this->callback;
        }

        if (callback) {
            callback(level, message);
        }
    }

    void Logger::Debug(const std::string& message) const {
        Log(LogLevel::Debug, message);
    }

    void Logger::Info(const std::string& message) const {
        Log(LogLevel::Info, message);
    }

    void Logger::Warning(const std::string& message) const {
        Log(LogLevel::Warning, message);
    }

    void Logger::Error(const std::string& message) const {
        Log(LogLevel::Error, message);
    }
}
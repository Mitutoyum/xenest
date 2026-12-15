#pragma once

#include <mutex>
#include <string>
#include <optional>
#include <functional>

namespace Executor {
    enum class LogLevel {
        Debug,
        Info,
        Warning,
        Error
    };
    
    using LogCallback = std::function<void(LogLevel, const std::string&)>;

    class Logger {
    private:
        mutable std::mutex mutex;
        LogCallback callback;
    public:
        void SetCallback(LogCallback callback);

        void Log(LogLevel level, const std::string& message) const;
        void Debug(const std::string& message) const;
        void Info(const std::string& message) const;
        void Warning(const std::string& message) const;
        void Error(const std::string& message) const;
    };
}
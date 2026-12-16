#include "executor/executor.h"
#include "engine/engine.h"
#include "metadata.h"

#include <span>
#include <memory>
#include <string>
#include <cstring>
#include <expected>
#include <algorithm>
#include <Windows.h>

namespace {
    std::unique_ptr<Executor::Engine> engine;
    HANDLE instance_mutex = nullptr;

    ExecutorError last_error_code = EXECUTOR_OK;
    std::string last_error_message;

    void ClearError()  {
        last_error_code = EXECUTOR_OK;
        last_error_message.clear();
    }

    void SetError(ExecutorError code, const char* message) {
        last_error_code = code;
        last_error_message = message ? message : "";
    }

    void SetError(ExecutorError code, const std::string& message) {
        last_error_code = code;
        last_error_message = message;
    }
}

extern "C" {
    EXECUTOR_API ExecutorBool Executor_Create(void) {
        std::string executor_name = EXECUTOR_NAME;
        
        if (engine) {
            SetError(
                EXECUTOR_ERR_ALREADY_RUNNING,
                executor_name + " is already running"
            );
            return EXECUTOR_FALSE;
        }

        HANDLE mutex = CreateMutexA(
            nullptr,
            TRUE,
            executor_name.c_str()
        );

        if (!mutex) {
            SetError(
                EXECUTOR_ERR_UNKNOWN,
                "Failed to create instance mutex"
            );
            return EXECUTOR_FALSE;
        }

        if (GetLastError() == ERROR_ALREADY_EXISTS) {
            CloseHandle(mutex);
            SetError(
                EXECUTOR_ERR_ALREADY_RUNNING,
                executor_name + " is already running"
            );
            return EXECUTOR_FALSE;
        }

        engine = std::make_unique<Executor::Engine>();
        instance_mutex = mutex;

        ClearError();
        return EXECUTOR_TRUE;
    }

    EXECUTOR_API void Executor_Destroy(void) {
        engine.reset();

        if (instance_mutex) {
            ReleaseMutex(instance_mutex);
            CloseHandle(instance_mutex);
            instance_mutex = nullptr;
        }

        ClearError();
    }

    EXECUTOR_API ExecutorBool Executor_Attach(uint32_t PID) {
       if (!engine) {
            SetError(EXECUTOR_ERR_NOT_INITIALIZED, "Executor has not been initialized");
            return EXECUTOR_FALSE;
       }

       auto result = engine->Attach(PID);

        if (!result) {
            SetError(EXECUTOR_ERR_INJECT_FAILED, result.error());
            return EXECUTOR_FALSE;
        }

        ClearError();
        return EXECUTOR_TRUE;
    }

    EXECUTOR_API ExecutorBool Executor_AttachAll(void) {
        if (!engine) {
            SetError(EXECUTOR_ERR_NOT_INITIALIZED, "Executor has not been initialized");
            return EXECUTOR_FALSE;
       }

       auto result = engine->AttachAll();

        if (!result) {
            SetError(EXECUTOR_ERR_INJECT_FAILED, result.error());
            return EXECUTOR_FALSE;
        }

        ClearError();
        return EXECUTOR_TRUE;
    }

    EXECUTOR_API ExecutorBool Executor_Execute(uint32_t PID, const char* source) {
        if (!engine) {
            SetError(EXECUTOR_ERR_NOT_INITIALIZED, "Executor has not been initialized");
            return EXECUTOR_FALSE;
       }

        if (!source) {
            SetError(
                EXECUTOR_ERR_INVALID_ARGUMENT,
                "Source cannot be null"
            );

            return EXECUTOR_FALSE;
        }

       auto result = engine->Execute(PID, source);

        if (!result) {
            SetError(EXECUTOR_ERR_EXECUTE_FAILED, result.error());
            return EXECUTOR_FALSE;
        }

        ClearError();
        return EXECUTOR_TRUE;
    }

    EXECUTOR_API ExecutorBool Executor_ExecuteAll(const char* source) {
        if (!engine) {
            SetError(EXECUTOR_ERR_NOT_INITIALIZED, "Executor has not been initialized");
            return EXECUTOR_FALSE;
       }

        if (!source) {
            SetError(EXECUTOR_ERR_INVALID_ARGUMENT, "Source cannot be null");
            return EXECUTOR_FALSE;
        }

       auto result = engine->ExecuteAll(source);
        if (!result) {
            SetError(EXECUTOR_ERR_EXECUTE_FAILED, result.error());
            return EXECUTOR_FALSE;
        }

        ClearError();
        return EXECUTOR_TRUE;
    }

    EXECUTOR_API ExecutorError Executor_GetLastErrorCode(void) {
        return last_error_code;
    }

    EXECUTOR_API int Executor_GetLastErrorMessage(char* out_buffer, int buffer_size) {
        const int required = static_cast<int>(last_error_message.size()) + 1;

        if (out_buffer && buffer_size > 0) {
            const int count = std::min(required - 1, buffer_size - 1);

            std::memcpy(
                out_buffer,
                last_error_message.data(),
                count
            );

            out_buffer[count] = '\0';
        }

        return required;
    }

    EXECUTOR_API const char* Executor_GetName(void) {
        return EXECUTOR_NAME;
    }

    EXECUTOR_API const char* Executor_GetVersion(void) {
        return EXECUTOR_VERSION;
    }

    EXECUTOR_API void Executor_SetLogCallback(ExecutorLogCallback callback, void* userdata) {
        if (!engine || !callback) return;

        engine->SetLogCallback([callback, userdata](Executor::LogLevel level, const std::string& message) {
            ExecutorLogLevel api_level;

            switch (level) {
                case Executor::LogLevel::Debug:   api_level = EXECUTOR_LOG_DEBUG;   break;
                case Executor::LogLevel::Info:    api_level = EXECUTOR_LOG_INFO;    break;
                case Executor::LogLevel::Warning: api_level = EXECUTOR_LOG_WARNING; break;
                case Executor::LogLevel::Error:   api_level = EXECUTOR_LOG_ERROR;   break;
                default:                          api_level = EXECUTOR_LOG_INFO;   break;
            }
            
            callback(api_level, message.c_str(), userdata);
        });
    }

    EXECUTOR_API void Executor_SetAutoInject(ExecutorBool toggle) {
        if (!engine) return;

        engine->SetAutoInject(toggle);
    }

    EXECUTOR_API void Executor_SetAutoExecute(ExecutorBool toggle) {
        if (!engine) return;

        engine->SetAutoExecute(toggle);
    }
}
#pragma once
#include <stdint.h>
#include <stdbool.h>

#ifdef EXECUTOR_EXPORTS
#define EXECUTOR_API __declspec(dllexport)
#else
#define EXECUTOR_API __declspec(dllimport)
#endif


#ifdef __cplusplus
extern "C" {
#endif

typedef uint8_t ExecutorBool;

#define EXECUTOR_FALSE ((ExecutorBool)0)
#define EXECUTOR_TRUE  ((ExecutorBool)1)

typedef enum ExecutorError {
    EXECUTOR_OK = 0,
    EXECUTOR_ERR_ALREADY_RUNNING,
    EXECUTOR_ERR_NOT_INITIALIZED,
    EXECUTOR_ERR_INITSCRIPT_MISSING,
    EXECUTOR_ERR_INITSCRIPT_INVALID,
    EXECUTOR_ERR_INVALID_ARGUMENT,
    EXECUTOR_ERR_INVALID_PID,
    EXECUTOR_ERR_PROCESS_ACCESS_DENIED,
    EXECUTOR_ERR_INJECT_FAILED,
    EXECUTOR_ERR_EXECUTE_FAILED,
    EXECUTOR_ERR_UNKNOWN,
} ExecutorError;

typedef enum ExecutorLogLevel {
    EXECUTOR_LOG_DEBUG = 0,
    EXECUTOR_LOG_INFO,
    EXECUTOR_LOG_WARNING,
    EXECUTOR_LOG_ERROR,
} ExecutorLogLevel;

typedef void (*ExecutorLogCallback)(ExecutorLogLevel level, const char* message, void* userdata);

EXECUTOR_API ExecutorBool Executor_Create(void);
EXECUTOR_API void Executor_Destroy(void);

EXECUTOR_API ExecutorBool Executor_Attach(uint32_t PID);
EXECUTOR_API ExecutorBool Executor_AttachAll(void);

EXECUTOR_API ExecutorBool Executor_Execute(uint32_t PID, const char* source);
EXECUTOR_API ExecutorBool Executor_ExecuteAll(const char* source);

EXECUTOR_API ExecutorError Executor_GetLastErrorCode(void);
EXECUTOR_API int Executor_GetLastErrorMessage(char* out_buffer, int buffer_size);

EXECUTOR_API const char* Executor_GetName(void);
EXECUTOR_API const char* Executor_GetVersion(void);

EXECUTOR_API void Executor_SetLogCallback(ExecutorLogCallback callback, void* userdata);
EXECUTOR_API void Executor_SetAutoInject(ExecutorBool toggle);
EXECUTOR_API void Executor_SetAutoExecute(ExecutorBool toggle);

#ifdef __cplusplus
}
#endif
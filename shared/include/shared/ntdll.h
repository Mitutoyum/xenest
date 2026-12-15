#pragma once

#include <Windows.h>

typedef LONG NTSTATUS;

extern "C" {
    __declspec(dllimport) NTSTATUS NTAPI NtReadVirtualMemory(
        HANDLE,
        PVOID,
        PVOID,
        SIZE_T,
        PSIZE_T
    );

    __declspec(dllimport) NTSTATUS NTAPI NtWriteVirtualMemory(
        HANDLE,
        PVOID,
        PVOID,
        SIZE_T,
        PSIZE_T
    );
}
#pragma once

#include <Windows.h>
#include <string>
#include <vector>
#include <optional>
#include <expected>

#include "shared/ntdll.h"
#include "client/memory/encryptions.h"

namespace Executor {
    struct RTTICompleteObjectLocator {
        uint32_t signature;
        uint32_t offset;
        uint32_t cdOffset;
        uint32_t pTypeDescriptor;
        uint32_t pClassDescriptor;
        uint32_t pSelf;
    };

    struct PMD {
        int mdisp;
        int pdisp;
        int vdisp;
    };

    struct RTTITypeDescriptor {
        uintptr_t pVFTable;
        uintptr_t spare;
        char name[512];
    };

    struct RTTIClassHierarchyDescriptor {
        uint32_t signature;
        uint32_t attributes;
        uint32_t numBaseClasses;
        uint32_t pBaseClassArray;
    };

    struct RTTIBaseClassDescriptor {
        uint32_t pTypeDescriptor;
        uint32_t numContainedBases;
        PMD where;
        uint32_t attributes;
        uint32_t pClassDescriptor;
    };

    class Process {
    private:
        uint32_t PID;
        HANDLE handle;
        uintptr_t base_address;
    public:
        Process(uint32_t PID);
        ~Process();

        uintptr_t GetBaseAddress() const;
        uint32_t GetProcessId() const;
        HANDLE GetHandle() const;

        template <typename T>
        T Read(uintptr_t address) const {
            T buffer;

            NtReadVirtualMemory(handle, reinterpret_cast<PVOID>(address), &buffer, sizeof(buffer), nullptr);

            return buffer;
        }

        template <>
        inline std::string Read(uintptr_t address) const {
            uint64_t length = Read<uint64_t>(address + 0x10);

            address = (length >= 16) ? Read<uintptr_t>(address) : address;

            std::string buffer;
            buffer.resize(length);

            NtReadVirtualMemory(handle, reinterpret_cast<PVOID>(address), buffer.data(), length, nullptr);

            return buffer;
        }

        template <typename T>
        void Write(uintptr_t address, T buffer) const {
            NtWriteVirtualMemory(handle, reinterpret_cast<LPVOID>(address), &buffer, sizeof(T), nullptr);
        }

        template <>
        inline void Write<std::string>(uintptr_t address, std::string buffer) const {
            uintptr_t new_address = (Read<uint64_t>(address + 0x10) >= 16) ? Read<uintptr_t>(address) : address;

            size_t buffer_size = buffer.size();

            NtWriteVirtualMemory(handle, reinterpret_cast<PVOID>(new_address), reinterpret_cast<PVOID>(buffer.data()), buffer_size, nullptr);
            NtWriteVirtualMemory(handle, reinterpret_cast<PVOID>(address + 0x10), &buffer_size, sizeof(buffer_size), nullptr);
        }

        template <typename T>
        T ReadEncrypted(uintptr_t address, EncryptionType encryption, std::optional<uintptr_t> source_address = std::nullopt) const {
            T encrypted_value = Read<T>(address);
            T source = static_cast<T>(source_address.value_or(address));

            switch (encryption) {
            case EncryptionType::ADD:
                return encrypted_value + source;

            case EncryptionType::SUB:
                return source - encrypted_value;

            case EncryptionType::RSUB:
                return encrypted_value - source;

            case EncryptionType::XOR:
                return source ^ encrypted_value;

            case EncryptionType::NONE:
            default:
                return encrypted_value;
            }
        }

        template <typename T>
        void WriteEncrypted(uintptr_t address, T value, EncryptionType encryption, std::optional<uintptr_t> source_address = std::nullopt) const {
            T source = static_cast<T>(source_address.value_or(address));
            T encrypted_value;

            switch (encryption) {
            case EncryptionType::ADD: {
                encrypted_value = value - source;
                break;
            }
            case EncryptionType::SUB: {
                encrypted_value = source - value;
                break;
            }
            case EncryptionType::RSUB: {
                encrypted_value = value + source;
                break;
            }
            case EncryptionType::XOR: {
                encrypted_value = source ^ value;
                break;
            }
            case EncryptionType::NONE:
            default: {
                encrypted_value = value;
                break;
            }
            }

            Write<T>(address, encrypted_value);
        }

        std::string ReadRTTI(uintptr_t vtable) const;
        std::vector<std::string> ReadRTTIAll(uintptr_t vtable) const;

        bool ReadBuffer(uintptr_t address, void* out, size_t size, size_t* bytes_read = nullptr) const;
        bool WriteBuffer(uintptr_t address, const void* buffer, size_t size, size_t* bytes_read = nullptr) const;
    };
}
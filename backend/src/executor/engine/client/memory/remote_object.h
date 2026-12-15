#pragma once

#include "client/process.h"

namespace Executor {
	class RemoteObject {
	protected:
		uintptr_t address = 0;
		const Process* process = nullptr;
	public:
        RemoteObject() = default;
        RemoteObject(uintptr_t address, const Process* process);

		uintptr_t Self() const;
		virtual bool IsValid() const;

		template <typename T>
		T ReadFrom(uintptr_t offset) const {
			return process->Read<T>(address + offset);
		}

		template <typename T>
		void WriteTo(uintptr_t offset, T buffer) const {
			process->Write<T>(address + offset, buffer);
		}

        template <typename T>
        T ReadEncryptedFrom(
            uintptr_t offset,
            EncryptionType encryption,
            std::optional<uintptr_t> source_offset = std::nullopt
        ) const {
            return process->ReadEncrypted<T>(
                address + offset,
                encryption,
                source_offset.has_value()
                ? std::optional<uintptr_t>(address + source_offset.value())
                : std::nullopt
            );
        }

        template <typename T>
        void WriteEncryptedTo(
            uintptr_t offset,
            T value,
            EncryptionType encryption,
            std::optional<uintptr_t> source_offset = std::nullopt
        ) const {
            process->WriteEncrypted<T>(
                address + offset,
                value,
                encryption,
                source_offset.has_value()
                ? std::optional<uintptr_t>(address + source_offset.value())
                : std::nullopt
            );
        }
	};
}
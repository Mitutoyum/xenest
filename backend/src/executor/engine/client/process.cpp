#include "process.h"
#include "shared/process.h"

#include <vector>
#include <expected>
#include <stdexcept>
#include <Windows.h>

namespace Executor {
	Process::Process(uint32_t PID) : PID(PID), handle(nullptr), base_address(0) {
		handle = OpenProcess(PROCESS_ALL_ACCESS, FALSE, PID);

		if (!handle) {
			throw std::runtime_error(
				"Failed to open process " + std::to_string(PID)
			);
		}

		base_address = Shared::Process::FindBaseAddress(PID);

		if (!base_address) {
			CloseHandle(handle);
			handle = nullptr;

			throw std::runtime_error(
				"Failed to find base address of " + std::to_string(PID)
			);
		}
	}

	Process::~Process() {
		if (handle) {
			CloseHandle(handle);
		}
	}

	uintptr_t Process::GetBaseAddress() const {
		return base_address;
	}

	HANDLE Process::GetHandle() const {
		return handle;
	}

	uint32_t Process::GetProcessId() const {
		return PID;
	}

	std::string Process::ReadRTTI(uintptr_t vtable) const {
		uintptr_t col_address = Read<uintptr_t>(vtable - sizeof(uintptr_t));

		if (!col_address)
			return "";

		auto col = Read<RTTICompleteObjectLocator>(col_address);
		auto type_descriptor = Read<RTTITypeDescriptor>(GetBaseAddress() + col.pTypeDescriptor);

		return type_descriptor.name;
	}

	std::vector<std::string> Process::ReadRTTIAll(uintptr_t vtable) const {
		std::vector<std::string> names{};

		uintptr_t col_address = Read<uintptr_t>(vtable - sizeof(uintptr_t));

		if (!col_address)
			return names;

		auto col = Read<RTTICompleteObjectLocator>(col_address);

		if (!col.pClassDescriptor)
			return names;

		auto class_hierarchy_descriptor = Read<RTTIClassHierarchyDescriptor>(GetBaseAddress() + col.pClassDescriptor);

		if (!class_hierarchy_descriptor.pBaseClassArray)
			return names;

		uintptr_t base_class_array = GetBaseAddress() + class_hierarchy_descriptor.pBaseClassArray;

		if (!base_class_array)
			return names;

		if (class_hierarchy_descriptor.numBaseClasses <= 0 || class_hierarchy_descriptor.numBaseClasses >= 25)
			return names;

		for (int i = 0; i < class_hierarchy_descriptor.numBaseClasses; i++) {
			uint32_t base_class_descriptor_offset = Read<uint32_t>(base_class_array + (4 * i));

			if (!base_class_descriptor_offset)
				break;

			auto base_class_descriptor = Read<RTTIBaseClassDescriptor>(GetBaseAddress() + base_class_descriptor_offset);
			auto type_descriptor = Read<RTTITypeDescriptor>(GetBaseAddress() + base_class_descriptor.pTypeDescriptor);
			names.push_back(type_descriptor.name);
		}

		return names;
	}

	bool Process::ReadBuffer(uintptr_t address, void* out, size_t size, size_t* bytes_read) const {
		if (size == 0) return true;

		NTSTATUS success = NtReadVirtualMemory(
			handle,
			reinterpret_cast<PVOID>(address),
			out,
			size,
			bytes_read
		);

		return success >= 0;
	}

	bool Process::WriteBuffer(uintptr_t address, const void* buffer, size_t size, size_t* bytes_read) const {
		NTSTATUS success = NtWriteVirtualMemory(
			handle,
			reinterpret_cast<PVOID>(address),
			const_cast<PVOID>(buffer),
			size,
			bytes_read
		);

		return success >= 0;
	}
}
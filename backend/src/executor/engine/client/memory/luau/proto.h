#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
	class TValue;

	class Proto : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		TValue K() const;
		uintptr_t P() const;
		uintptr_t Code() const;
		std::string DebugName() const;

		int SizeK() const;
		int SizeP() const;
		int SizeCode() const;
		
		uint8_t MaxStackSize() const;
		uint8_t IsVarArg() const;
		uint8_t NumParams() const;
	};
}
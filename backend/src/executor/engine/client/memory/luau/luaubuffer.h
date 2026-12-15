#pragma once

#include "client/memory/remote_object.h"

namespace Executor::Luau {
	class LuauBuffer : public RemoteObject {
	public:
		using RemoteObject::RemoteObject;

		int GetLen() const;
		void SetLen(int len) const;

		//template <typename T>
		//void WriteData(uintptr_t offset, T value) const {
		//	WriteTo<T>(Offsets::LuauBuffer::Data + offset, value);
		//}

		//template <typename T>
		//T ReadData(uintptr_t offset) const {
		//	return ReadFrom<T>(Offsets::LuauBuffer::Data + offset);
		//}
	};
}
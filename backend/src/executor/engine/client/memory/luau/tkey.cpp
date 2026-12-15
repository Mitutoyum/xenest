#include "tkey.h"

#include "client/memory/offsets.h"

namespace Executor::Luau {
	unsigned TKey::GetTypeTag() const {
		return ReadFrom<uint32_t>(Offsets::TKey::Packed) & 0xF;
	}

	void TKey::SetTypeTag(unsigned tt) const {
		uint32_t packed = ReadFrom<uint32_t>(Offsets::TKey::Packed);

		packed &= ~0xF;
		packed |= (tt & 0xF);

		WriteTo<uint32_t>(Offsets::TKey::Packed, packed);
	}
}
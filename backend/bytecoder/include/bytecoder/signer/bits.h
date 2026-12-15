#pragma once

#include <cstdint>

namespace Executor {
    struct Bits {
		uint64_t low = 0;
		uint64_t high = 0;

		bool Test(int index) const;
		void Set(int index);
		int Top() const;
		bool Empty() const;

		Bits& operator^=(Bits other);
		friend Bits operator^(Bits left, Bits right);
		bool operator==(const Bits&) const = default;
	};
}
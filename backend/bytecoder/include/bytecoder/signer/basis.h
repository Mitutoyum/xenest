#pragma once

#include <array>
#include <vector>

#include "bits.h"

namespace Executor {
    struct Basis {
		std::array<Bits, 128> rows{ };
		int count{ 0 };

		void Insert(Bits value);
		Bits Reduce(Bits value) const;
		std::vector<Bits> Kernel() const;
	};
}
#pragma once

#include "basis.h"

namespace Executor {
	struct Layer {
		Basis previous;
		std::array<Bits, 96> images{ };
		std::array<Bits, 96> directions{ };
	};
}
#pragma once

#include <span>
#include <array>
#include <vector>
#include <cstdint>

#include "bits.h"
#include "layer.h"

namespace Executor {
	class Signer {
	private:
		Bits signature_constant;
		std::vector<Bits> signature_linear_a;
		std::vector<Bits> signature_linear_b;
		std::vector<Bits> signature_quadratic;

		std::vector<Bits> table;
		std::vector<Layer> layers;
		std::array<Bits, 128> linear{};
	private:
		Bits Polynomial(Bits value) const;
		Bits ByteTerm(int index, uint8_t value) const;
		void Prepare();

		Bits Evaluate(Bits value) const;
		std::array<uint8_t, 16> Solve(const std::array<uint8_t, 12>& target) const;
	public:
		Signer();	

		std::vector<uint8_t> Sign(std::span<const uint8_t> bytecode) const;
		bool Verify(std::span<const uint8_t> bytecode) const;
	};
}

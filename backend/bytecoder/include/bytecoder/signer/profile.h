#pragma once

#include <array>
#include <cstdint>

namespace Executor::Profile {
	inline constexpr size_t MinimumPayload = 1024;
	inline constexpr size_t MaximumPayload = 64 * 1024 * 1024;

	inline constexpr size_t TrailerSize = 24;
	inline constexpr uint32_t Key = 0x74171870;
	inline constexpr std::array<uint8_t, 4> Marker{ 0x32, 0xc4, 0x6a, 1 };
}

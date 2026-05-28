#pragma once
#include <cstdint>
#include <limits>

#undef max
#undef min


static inline constexpr std::uint8_t d4PosDefault{ std::numeric_limits<std::uint8_t>::max() - 2 };
static inline constexpr std::uint8_t d5PosDefault{ std::numeric_limits<std::uint8_t>::max() - 1 };

#pragma once
#include <cstdint>


enum class Bound : std::uint8_t {
	None = 0,
	AtMost = 1,
	AtLeast = 2,
	Exact = AtMost | AtLeast
};

Bound operator&(Bound l, Bound r) noexcept;
Bound operator|(Bound l, Bound r) noexcept;

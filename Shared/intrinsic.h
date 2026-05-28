#pragma once
#include <cstdint>

namespace intrinsic {
	std::uint32_t reset_lowest_set_bit(std::uint32_t x) noexcept;
	std::uint32_t trailing_zero_count(std::uint32_t x) noexcept;
	std::uint64_t reset_lowest_set_bit(std::uint64_t x) noexcept;
	std::uint64_t trailing_zero_count(std::uint64_t x) noexcept;

	std::int64_t llround(float x) noexcept;

	std::size_t hash_to_startgroup(std::size_t hash, std::size_t groups) noexcept;//used by histories
}

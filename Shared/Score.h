#pragma once
#include "Value.h"

/// @brief Score is like a Value, but used for pretty printing in the CLI
/// right now it is just a wrapper for Value, as the pretty printing is
/// already in operator<<(std::ostream&, Value)
class Score {
public:
	constexpr Score() noexcept = default;
	constexpr Score(const Score&) noexcept = default;
	constexpr Score(Score&&) noexcept = default;
	constexpr Score& operator=(const Score&) noexcept = default;
	constexpr Score& operator=(Score&&) noexcept = default;
	constexpr ~Score() noexcept = default;

	constexpr Score(Value v) noexcept : v{ v } {}
	constexpr operator Value() const noexcept { return v; }

private:
	Value v = Values::None;
};

#pragma once
#include <cstdint>

#include <iosfwd>


enum class State : std::uint8_t {
	None = 0,
	Ongoing,
	FugEscaped,
	DetsCaughtFug,
	NoMovesForFug,
	NoMovesForAllDets
};

std::ostream& operator<<(std::ostream& os, State s);

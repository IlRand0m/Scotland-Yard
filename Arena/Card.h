#pragma once
#include <cstdint>
#include <iosfwd>

enum class Card : std::uint8_t {
	None = 0,
	Taxi = 1,
	Bus = 2,
	Underground = 3,
	Black = 4,
	Double = 5
};

std::ostream& operator<<(std::ostream& os, Card card);
std::istream& operator>>(std::istream& is, Card& card);

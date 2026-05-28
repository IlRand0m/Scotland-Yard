#pragma once
#include <cstdint>
#include <iosfwd>

struct Move {
public:
	std::uint8_t fTo1;
	std::uint8_t fTo2;
	std::uint8_t fCard1;
	std::uint8_t fCard2;
	std::uint8_t d1to;
	std::uint8_t d1card;
	std::uint8_t d2to;
	std::uint8_t d2card;
	std::uint8_t d3to;
	std::uint8_t d3card;
	std::uint8_t d4to;
	std::uint8_t d4card;
	std::uint8_t d5to;
	std::uint8_t d5card;
	bool isFugMove;
	bool isFugDoubleMove;
};

std::ostream& operator<<(std::ostream& os, const Move& move);
std::istream& operator>>(std::istream& is, Move& move);

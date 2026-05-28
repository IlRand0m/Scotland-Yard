#pragma once
#include <cstdint>

#include <array>

#include <gsl/span>


class Board {
public:
	Board() noexcept(false);
	Board(const Board&) = delete;
	Board(Board&&) = delete;
	Board& operator=(const Board&) = delete;
	Board& operator=(Board&&) = delete;
	~Board() noexcept;

	std::uint8_t get_distance(std::uint8_t from, std::uint8_t to,
							  std::uint8_t taxCards, std::uint8_t busCards,
							  std::uint8_t undCards) const;
	std::uint8_t get_distance(std::uint8_t from, std::uint8_t to) const;

	//sharedFrom must be valid (position of fug)
	std::array<std::uint8_t, 5> group_distance(std::uint8_t sharedFrom, const std::array<std::uint8_t, 5>& tos,
											   const std::array<std::uint8_t, 5>& taxCards, const std::array<std::uint8_t, 5>& busCards,
											   const std::array<std::uint8_t, 5>& undCards) const;
	//sharedFrom must be valid (position of fug)
	std::array<std::uint8_t, 5> group_distance(std::uint8_t sharedFrom, const std::array<std::uint8_t, 5>& tos) const;

private:
	gsl::span<const std::array<std::uint8_t, 19701>, 406> dataSpan;
};

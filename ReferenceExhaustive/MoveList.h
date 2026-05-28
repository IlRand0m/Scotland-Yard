#pragma once
#include <cstdint>

#include <vector>

#include "Move.h"


enum class Card : std::uint8_t;


class MoveListIterator {
public:
	MoveListIterator(unsigned idx) noexcept;

	Move operator*() const noexcept;
	MoveListIterator& operator++() noexcept;

	friend bool operator==(MoveListIterator l, MoveListIterator r) noexcept;

private:
	unsigned m_idx = 0;
};

bool operator==(MoveListIterator l, MoveListIterator r) noexcept;


class MoveList {
public:
	MoveList() noexcept;
	MoveList(const MoveList&) = delete;
	MoveList(MoveList&& that) noexcept;
	MoveList& operator=(const MoveList&) = delete;
	MoveList& operator=(MoveList&&) = delete;
	~MoveList() noexcept;

	void emplace_back(std::uint8_t to, Card card);
	void emplace_back(std::uint8_t to1, Card card1, std::uint8_t to2, Card card2);
	void emplace_back(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card);
	void emplace_back(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card);
	void emplace_back(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card, std::uint8_t d5To, Card d5Card);

	bool empty() const noexcept;

	MoveListIterator begin() const noexcept;
	MoveListIterator end() const noexcept;

private:
	unsigned m_beg = 0;
	unsigned m_end = 0;
};

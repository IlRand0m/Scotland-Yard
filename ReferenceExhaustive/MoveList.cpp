#include "pch.h"

#include "MoveList.h"

#include <cassert>
#include <cstdint>

#include <vector>

#include "Move.h"


namespace {
	std::vector<Move> buffer{};
}

MoveList::MoveList() noexcept : m_beg{ static_cast<unsigned>(buffer.size()) }, m_end{ static_cast<unsigned>(buffer.size()) } {}

MoveList::MoveList(MoveList&& that) noexcept : m_beg{ that.m_beg }, m_end{ that.m_end } {}

MoveList::~MoveList() noexcept {
	if (!empty()) {
		assert(m_end == buffer.size());
		buffer.erase(buffer.begin() + m_beg, buffer.begin() + m_end);
		m_end = m_beg;
	}
}

void MoveList::emplace_back(std::uint8_t to, Card card) {
	assert(m_end == buffer.size());
	buffer.emplace_back(to, card);
	++m_end;
}

void MoveList::emplace_back(std::uint8_t to1, Card card1, std::uint8_t to2, Card card2) {
	assert(m_end == buffer.size());
	buffer.emplace_back(to1, card1, to2, card2);
	++m_end;
}

void MoveList::emplace_back(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card) {
	assert(m_end == buffer.size());
	buffer.emplace_back(d1To, d1Card, d2To, d2Card, d3To, d3Card);
	++m_end;
}

void MoveList::emplace_back(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card) {
	assert(m_end == buffer.size());
	buffer.emplace_back(d1To, d1Card, d2To, d2Card, d3To, d3Card, d4To, d4Card);
	++m_end;
}

void MoveList::emplace_back(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card, std::uint8_t d5To, Card d5Card) {
	assert(m_end == buffer.size());
	buffer.emplace_back(d1To, d1Card, d2To, d2Card, d3To, d3Card, d4To, d4Card, d5To, d5Card);
	++m_end;
}

bool MoveList::empty() const noexcept {
	return m_beg == m_end;
}

MoveListIterator MoveList::begin() const noexcept {
	return MoveListIterator{ m_beg };
}

MoveListIterator MoveList::end() const noexcept {
	return MoveListIterator{ m_end };
}

MoveListIterator::MoveListIterator(unsigned idx) noexcept : m_idx{ idx } {}

Move MoveListIterator::operator*() const noexcept {
	return buffer[m_idx];
}

MoveListIterator& MoveListIterator::operator++() noexcept {
	++m_idx;
	return *this;
}

bool operator==(MoveListIterator l, MoveListIterator r) noexcept {
	return l.m_idx == r.m_idx;
}

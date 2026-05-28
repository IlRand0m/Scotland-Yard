#include "pch.h"

#include "MoveStorage.h"

#include <cstdint>
#include <cstring>

#include <bit>
#include <ostream>

#include "Card.h"
#include "DetDefaultPos.h"
#include "Move.h"
#include "Player.h"


static_assert(sizeof(MoveStorage) == 7);
static_assert(alignof(MoveStorage) == 1);

MoveStorage::MoveStorage() noexcept = default;
MoveStorage::MoveStorage(const MoveStorage&) noexcept = default;
MoveStorage::MoveStorage(MoveStorage&&) noexcept = default;
MoveStorage& MoveStorage::operator=(const MoveStorage&) noexcept = default;
MoveStorage& MoveStorage::operator=(MoveStorage&&) noexcept = default;
MoveStorage::~MoveStorage() noexcept = default;

MoveStorage::MoveStorage(NoneTag) noexcept : m_data{ 0, 0, 0, 0, 0, 0, 0 } {}

MoveStorage::MoveStorage(const Move& o) noexcept : m_data{ 0, 0, 0, 0, 0, 0, 0 } {
	if (o.is_fug_move()) {
		set_f_move_dest1(o.fug_to1());
		set_f_move_card1(o.fug_card1());
		set_f_move_dest2(o.fug_to2());
		set_f_move_card2(o.fug_card2());
		set_as_f_move();
	} else {
		set_d1_move_dest(o.det1_to());
		set_d2_move_dest(o.det2_to());
		set_d3_move_dest(o.det3_to());
		set_d4_move_dest(o.det4_to());
		set_d5_move_dest(o.det5_to());
		set_d1_move_card(o.det1_card());
		set_d2_move_card(o.det2_card());
		set_d3_move_card(o.det3_card());
		set_d4_move_card(o.det4_card());
		set_d5_move_card(o.det5_card());
		set_as_d_move();
	}
}

MoveStorage::MoveStorage(std::uint8_t to, Card card) noexcept : m_data{} {
	set_f_move_dest1(to);
	set_f_move_card1(card);
	set_as_f_move();
}

MoveStorage::MoveStorage(std::uint8_t to1, Card card1, std::uint8_t to2, Card card2) noexcept : m_data{} {
	set_f_move_dest1(to1);
	set_f_move_card1(card1);
	set_f_move_dest2(to2);
	set_f_move_card2(card2);
	set_as_f_move();
}

MoveStorage::MoveStorage(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card) noexcept
	: MoveStorage{ d1To, d1Card, d2To, d2Card, d3To, d3Card, d4PosDefault, Card::None } {}

MoveStorage::MoveStorage(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card) noexcept
	: MoveStorage{ d1To, d1Card, d2To, d2Card, d3To, d3Card, d4To, d4Card, d5PosDefault, Card::None } {}

MoveStorage::MoveStorage(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card, std::uint8_t d5To, Card d5Card) noexcept : m_data{} {
	set_d1_move_dest(d1To);
	set_d2_move_dest(d2To);
	set_d3_move_dest(d3To);
	set_d4_move_dest(d4To);
	set_d5_move_dest(d5To);
	set_d1_move_card(d1Card);
	set_d2_move_card(d2Card);
	set_d3_move_card(d3Card);
	set_d4_move_card(d4Card);
	set_d5_move_card(d5Card);
	set_as_d_move();
}

bool MoveStorage::is_null() const noexcept {
	const void* v{ this };

#pragma warning(suppress: 26429)
	const char* p{ static_cast<const char*>(v) };

	std::uint32_t v0{};
	std::memcpy(&v0, p, sizeof(std::uint32_t));

	std::uint32_t v1{};
#pragma warning(suppress: 26481)
	std::memcpy(&v1, p + 3, sizeof(std::uint32_t));

	const std::uint32_t msk{ v0 | v1 };

	const bool result{ msk == 0 };

	return result;
}

bool MoveStorage::not_null() const noexcept {
	return !is_null();
}


bool MoveStorage::is_fug_move() const noexcept {
	return (m_data[6] & 0b10000000) == 0;
}

bool MoveStorage::fug_is_double() const noexcept {
	return fug_card2() != Card::None;
}

std::uint8_t MoveStorage::fug_to1() const noexcept {
#pragma warning(suppress: 26458)
	return m_data[0];
}

std::uint8_t MoveStorage::fug_to2() const noexcept {
#pragma warning(suppress: 26458)
	return m_data[1];
}

Card MoveStorage::fug_card1() const noexcept {
#pragma warning(suppress: 26458)
	return static_cast<Card>(m_data[2] & 0b111);
}

Card MoveStorage::fug_card2() const noexcept {
#pragma warning(suppress: 26458)
	return static_cast<Card>((m_data[2] >> 3) & 0b111);
}


std::uint8_t MoveStorage::det1_to() const noexcept {
	return m_data[0];
}

std::uint8_t MoveStorage::det2_to() const noexcept {
	return m_data[1];
}

std::uint8_t MoveStorage::det3_to() const noexcept {
	return m_data[2];
}

std::uint8_t MoveStorage::det4_to() const noexcept {
	return m_data[3];
}

std::uint8_t MoveStorage::det5_to() const noexcept {
	return m_data[4];
}


Card MoveStorage::det1_card() const noexcept {
	return static_cast<Card>(m_data[5] & 0b11);
}

Card MoveStorage::det2_card() const noexcept {
	return static_cast<Card>((m_data[5] >> 2) & 0b11);
}

Card MoveStorage::det3_card() const noexcept {
	return static_cast<Card>((m_data[5] >> 4) & 0b11);
}

Card MoveStorage::det4_card() const noexcept {
	return static_cast<Card>((m_data[5] >> 6) & 0b11);
}

Card MoveStorage::det5_card() const noexcept {
	return static_cast<Card>(m_data[6] & 0b11);
}


template <>
std::uint8_t MoveStorage::to<Player::D1>() const noexcept {
	return det1_to();
}

template <>
std::uint8_t MoveStorage::to<Player::D2>() const noexcept {
	return det2_to();
}

template <>
std::uint8_t MoveStorage::to<Player::D3>() const noexcept {
	return det3_to();
}

template <>
std::uint8_t MoveStorage::to<Player::D4>() const noexcept {
	return det4_to();
}

template <>
std::uint8_t MoveStorage::to<Player::D5>() const noexcept {
	return det5_to();
}


template <>
Card MoveStorage::card<Player::D1>() const noexcept {
	return det1_card();
}

template <>
Card MoveStorage::card<Player::D2>() const noexcept {
	return det2_card();
}

template <>
Card MoveStorage::card<Player::D3>() const noexcept {
	return det3_card();
}

template <>
Card MoveStorage::card<Player::D4>() const noexcept {
	return det4_card();
}

template <>
Card MoveStorage::card<Player::D5>() const noexcept {
	return det5_card();
}


void MoveStorage::clear() noexcept {
	constexpr std::uint32_t v{ 0 };
	std::memcpy(m_data + 3, &v, sizeof(v));
	std::memcpy(m_data, &v, sizeof(v));
}


void MoveStorage::set_f_move_dest1(std::uint8_t to) noexcept {
#pragma warning(suppress: 26458)
	m_data[0] = to;
}

void MoveStorage::set_f_move_dest2(std::uint8_t to) noexcept {
#pragma warning(suppress: 26458)
	m_data[1] = to;
}

void MoveStorage::set_f_move_card1(Card card) noexcept {
#pragma warning(suppress: 26458)
	m_data[2] &= 0b11000111;
#pragma warning(suppress: 26458)
	m_data[2] |= static_cast<std::uint8_t>(card);
}

void MoveStorage::set_f_move_card2(Card card) noexcept {
#pragma warning(suppress: 26458)
	m_data[2] &= 0b11111000;
#pragma warning(suppress: 26458)
	m_data[2] |= static_cast<std::uint8_t>(card) << 3;
}

void MoveStorage::set_as_f_move() noexcept {
	m_data[6] &= 0b01111111;
}


void MoveStorage::set_d1_move_dest(std::uint8_t to) noexcept {
	m_data[0] = to;
}

void MoveStorage::set_d2_move_dest(std::uint8_t to) noexcept {
	m_data[1] = to;
}

void MoveStorage::set_d3_move_dest(std::uint8_t to) noexcept {
	m_data[2] = to;
}

void MoveStorage::set_d4_move_dest(std::uint8_t to) noexcept {
	m_data[3] = to;
}

void MoveStorage::set_d5_move_dest(std::uint8_t to) noexcept {
	m_data[4] = to;
}

void MoveStorage::set_d1_move_card(Card card) noexcept {
	const auto writeval{ static_cast<std::uint8_t>(card) & 0b11 };
	std::uint8_t& ref{ m_data[5] };
	ref &= ~0b11;
	ref |= writeval;
}

void MoveStorage::set_d2_move_card(Card card) noexcept {
	const auto writeval{ static_cast<std::uint8_t>(card) & 0b11 };
	std::uint8_t& ref{ m_data[5] };
	ref &= ~0b1100;
	ref |= writeval << 2;
}

void MoveStorage::set_d3_move_card(Card card) noexcept {
	const auto writeval{ static_cast<std::uint8_t>(card) & 0b11 };
	std::uint8_t& ref{ m_data[5] };
	ref &= ~0b110000;
	ref |= writeval << 4;
}

void MoveStorage::set_d4_move_card(Card card) noexcept {
	const auto writeval{ static_cast<std::uint8_t>(card) & 0b11 };
	std::uint8_t& ref{ m_data[5] };
	ref &= ~0b11000000;
	ref |= writeval << 6;
}

void MoveStorage::set_d5_move_card(Card card) noexcept {
	const auto writeval{ static_cast<std::uint8_t>(card) & 0b11 };
	std::uint8_t& ref{ m_data[6] };
	ref &= ~0b11;
	ref |= writeval;
}

void MoveStorage::set_as_d_move() noexcept {
	m_data[6] |= 0b10000000;
}


std::ostream& operator<<(std::ostream& os, const MoveStorage& move) {
	if (move.is_fug_move()) {
		if (move.fug_is_double()) {
			os << '(' << move.fug_card1()
				<< "->" << move.fug_to1() + 1
				<< ',' << move.fug_card2()
				<< "->" << move.fug_to2() + 1
				<< ')';
		} else {
			os << move.fug_card1()
				<< "->" << move.fug_to1() + 1;
		}
	} else {
		os << '(';
		if (move.det1_card() != Card::None) {
			os << move.det1_card() << "->" << +move.det1_to() + 1 << ',';
		} else {
			os << "{},";
		}
		if (move.det2_card() != Card::None) {
			os << move.det2_card() << "->" << +move.det2_to() + 1 << ',';
		} else {
			os << "{},";
		}
		if (move.det3_card() != Card::None) {
			os << move.det3_card() << "->" << +move.det3_to() + 1 << ',';
		} else {
			os << "{},";
		}
		if (move.det4_card() != Card::None) {
			os << move.det4_card() << "->" << +move.det4_to() + 1 << ',';
		} else {
			os << "{},";
		}
		if (move.det5_card() != Card::None) {
			os << move.det5_card() << "->" << +move.det5_to() + 1;
		} else {
			os << "{}";
		}
		os << ')';
	}
	return os;
}


std::size_t hash(MoveStorage m) noexcept {
	if constexpr (sizeof(MoveStorage) <= sizeof(std::size_t)) {
		std::size_t result{ 0 };
		std::memcpy(&result, &m, sizeof(MoveStorage));
		return result;
	} else {
		std::size_t result{ 0 };
		for (const std::uint8_t v : m.m_data) {
			result ^= v;
			result = std::rotl(result, 8);
		}
		return result;
	}
}

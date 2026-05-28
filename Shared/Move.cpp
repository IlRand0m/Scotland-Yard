#include "pch.h"

#include "Move.h"

#include <cstdint>

#include <istream>
#include <ostream>
#include <type_traits>

#include "Card.h"
#include "DetDefaultPos.h"
#include "Exceptions.h"
#include "MoveStorage.h"
#include "Player.h"


static_assert(sizeof(Move) == 8);
static_assert(alignof(Move) == 8);


Move::Move() noexcept = default;
Move::Move(const Move&) noexcept = default;
Move::Move(Move&&) noexcept = default;
Move& Move::operator=(const Move&) noexcept = default;
Move& Move::operator=(Move&&) noexcept = default;
Move::~Move() noexcept = default;

Move::Move(NoneTag) noexcept : m_data{ 0 } {}

Move::Move(const MoveStorage& o) noexcept : m_data{ 0 } {
	if (o.is_fug_move()) {
		set_f_move_dest1(o.fug_to1());
		set_f_move_card1(o.fug_card1());
		if (o.fug_is_double()) {
			set_f_move_dest2(o.fug_to2());
			set_f_move_card2(o.fug_card2());
		}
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

Move::Move(std::uint8_t to) noexcept : m_data{ 0 } {
	set_as_f_move();
	set_f_move_dest1(to);
	set_as_f_alt();
}

Move::Move(std::uint8_t to, Card card) noexcept : m_data{ 0 } {
	set_f_move_dest1(to);
	set_f_move_card1(card);
	set_as_f_move();
}

Move::Move(std::uint8_t to1, Card card1, std::uint8_t to2, Card card2) noexcept : m_data{ 0 } {
	set_f_move_dest1(to1);
	set_f_move_card1(card1);
	set_f_move_dest2(to2);
	set_f_move_card2(card2);
	set_as_f_move();
}

Move::Move(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card) noexcept
	: Move{ d1To, d1Card, d2To, d2Card, d3To, d3Card, d4PosDefault, Card::None } {}

Move::Move(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card) noexcept
	: Move{ d1To, d1Card, d2To, d2Card, d3To, d3Card, d4To, d4Card, d5PosDefault, Card::None } {}

Move::Move(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card, std::uint8_t d5To, Card d5Card) noexcept : m_data{} {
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


bool Move::is_null() const noexcept {
	return m_data == 0;
}

bool Move::not_null() const noexcept {
	return !is_null();
}


bool Move::is_fug_move() const noexcept {
	std::uint8_t v = (m_data >> 48) & 0xFF;
	v &= 128ui8;
	return v == 0;
}

bool Move::fug_is_double() const noexcept {
	return fug_card2() != Card::None;
}

std::uint8_t Move::fug_to1() const noexcept {
	return (m_data >> 0) & 0xFF;
}

std::uint8_t Move::fug_to2() const noexcept {
	return (m_data >> 8) & 0xFF;
}

Card Move::fug_card1() const noexcept {
	return static_cast<Card>((m_data >> 16) & 0b111);
}

Card Move::fug_card2() const noexcept {
	return static_cast<Card>((m_data >> 19) & 0b111);
}


std::uint8_t Move::det1_to() const noexcept {
	return (m_data >> 0) & 0xFF;
}

std::uint8_t Move::det2_to() const noexcept {
	return (m_data >> 8) & 0xFF;
}

std::uint8_t Move::det3_to() const noexcept {
	return (m_data >> 16) & 0xFF;
}

std::uint8_t Move::det4_to() const noexcept {
	return (m_data >> 24) & 0xFF;
}

std::uint8_t Move::det5_to() const noexcept {
	return (m_data >> 32) & 0xFF;
}


Card Move::det1_card() const noexcept {
	return static_cast<Card>((m_data >> 40) & 0b11);
}

Card Move::det2_card() const noexcept {
	return static_cast<Card>((m_data >> 42) & 0b11);
}

Card Move::det3_card() const noexcept {
	return static_cast<Card>((m_data >> 44) & 0b11);
}

Card Move::det4_card() const noexcept {
	return static_cast<Card>((m_data >> 46) & 0b11);
}

Card Move::det5_card() const noexcept {
	return static_cast<Card>((m_data >> 48) & 0b11);
}

unsigned Move::det_amount_moving_dets() const noexcept {
	unsigned acc{ det1_card() != Card::None ? 1u : 0u };
	acc += det2_card() != Card::None ? 1u : 0u;
	acc += det3_card() != Card::None ? 1u : 0u;
	acc += det4_card() != Card::None ? 1u : 0u;
	acc += det5_card() != Card::None ? 1u : 0u;
	return acc;
}


template <>
std::uint8_t Move::to<Player::D1>() const noexcept {
	return det1_to();
}

template <>
std::uint8_t Move::to<Player::D2>() const noexcept {
	return det2_to();
}

template <>
std::uint8_t Move::to<Player::D3>() const noexcept {
	return det3_to();
}

template <>
std::uint8_t Move::to<Player::D4>() const noexcept {
	return det4_to();
}

template <>
std::uint8_t Move::to<Player::D5>() const noexcept {
	return det5_to();
}


template <>
Card Move::card<Player::D1>() const noexcept {
	return det1_card();
}

template <>
Card Move::card<Player::D2>() const noexcept {
	return det2_card();
}

template <>
Card Move::card<Player::D3>() const noexcept {
	return det3_card();
}

template <>
Card Move::card<Player::D4>() const noexcept {
	return det4_card();
}

template <>
Card Move::card<Player::D5>() const noexcept {
	return det5_card();
}


void Move::clear() noexcept {
	m_data = 0;
}


void Move::set_f_move_dest1(std::uint8_t to) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0xFF } << 0);
	v |= (static_cast<std::uint64_t>(to) << 0);
	m_data = v;
}

void Move::set_f_move_dest2(std::uint8_t to) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0xFF } << 8);
	v |= (static_cast<std::uint64_t>(to) << 8);
	m_data = v;
}

void Move::set_f_move_card1(Card card) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0b111 } << 16);
	v |= (static_cast<std::uint64_t>(card) << 16);
	m_data = v;
}

void Move::set_f_move_card2(Card card) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0b111 } << 19);
	v |= (static_cast<std::uint64_t>(card) << 19);
	m_data = v;
}

void Move::set_as_f_move() noexcept {
	m_data &= ~(std::uint64_t{ 1 } << 55);
}

void Move::set_as_f_alt() noexcept {
	m_data |= std::uint64_t{ 1 } << 56;
}


void Move::set_d1_move_dest(std::uint8_t to) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0xFF } << 0);
	v |= (static_cast<std::uint64_t>(to) << 0);
	m_data = v;
}

void Move::set_d2_move_dest(std::uint8_t to) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0xFF } << 8);
	v |= (static_cast<std::uint64_t>(to) << 8);
	m_data = v;
}

void Move::set_d3_move_dest(std::uint8_t to) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0xFF } << 16);
	v |= (static_cast<std::uint64_t>(to) << 16);
	m_data = v;
}

void Move::set_d4_move_dest(std::uint8_t to) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0xFF } << 24);
	v |= (static_cast<std::uint64_t>(to) << 24);
	m_data = v;
}

void Move::set_d5_move_dest(std::uint8_t to) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0xFF } << 32);
	v |= (static_cast<std::uint64_t>(to) << 32);
	m_data = v;
}

void Move::set_d1_move_card(Card card) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0b11 } << 40);
	v |= ((static_cast<std::uint64_t>(card) & 0b11) << 40);
	m_data = v;
}

void Move::set_d2_move_card(Card card) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0b11 } << 42);
	v |= ((static_cast<std::uint64_t>(card) & 0b11) << 42);
	m_data = v;
}

void Move::set_d3_move_card(Card card) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0b11 } << 44);
	v |= ((static_cast<std::uint64_t>(card) & 0b11) << 44);
	m_data = v;
}

void Move::set_d4_move_card(Card card) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0b11 } << 46);
	v |= ((static_cast<std::uint64_t>(card) & 0b11) << 46);
	m_data = v;
}

void Move::set_d5_move_card(Card card) noexcept {
	std::uint64_t v = m_data;
	v &= ~(std::uint64_t{ 0b11 } << 48);
	v |= ((static_cast<std::uint64_t>(card) & 0b11) << 48);
	m_data = v;
}

void Move::set_as_d_move() noexcept {
	m_data |= std::uint64_t{ 1 } << 55;
}


bool operator==(Move l, Move r) noexcept {
	return l.m_data == r.m_data;
}

bool operator!=(Move l, Move r) noexcept {
	return l.m_data != r.m_data;
}

bool operator<(Move l, Move r) noexcept {
	return l.m_data < r.m_data;
}

bool operator<=(Move l, Move r) noexcept {
	return l.m_data <= r.m_data;
}

bool operator>(Move l, Move r) noexcept {
	return l.m_data > r.m_data;
}

bool operator>=(Move l, Move r) noexcept {
	return l.m_data >= r.m_data;
}

std::ostream& operator<<(std::ostream& os, const Move& move) {
	if (move.is_fug_move()) {
		os << 'f';
		if (move.fug_is_double()) {
			os << '1';
			os << move.fug_card1();
			os << move.fug_to1() + 1;
			os << move.fug_card2();
			os << move.fug_to2() + 1;
			return os;
		} else {
			os << '0';
			os << move.fug_card1();
			os << move.fug_to1() + 1;
			return os;
		}
	} else {
		os << 'd';
		os << move.det1_card();
		os << move.det1_to() + 1;
		os << move.det2_card();
		os << move.det2_to() + 1;
		os << move.det3_card();
		os << move.det3_to() + 1;
		os << move.det4_card();
		os << move.det4_to() + 1;
		os << move.det5_card();
		os << move.det5_to() + 1;
		return os;
	}
}

std::istream& operator>>(std::istream& is, Move& move) {
	while (is.peek() == ' ') {
		is.ignore();
	}

	char leadingChar{};
	is >> leadingChar;
	if (leadingChar == 'f') {
		move.set_as_f_move();
		char doubleMoveFlag{};
		is >> doubleMoveFlag;
		if (doubleMoveFlag == '1') {
			Card crd{};
			int tmp{};
			is >> crd;
			move.set_f_move_card1(crd);
			is >> tmp;
			move.set_f_move_dest1(static_cast<std::uint8_t>(tmp - 1));
			is >> crd;
			move.set_f_move_card2(crd);
			is >> tmp;
			move.set_f_move_dest2(static_cast<std::uint8_t>(tmp - 1));
			return is;
		} else if (doubleMoveFlag == '0') {
			Card crd{};
			int tmp{};
			is >> crd;
			move.set_f_move_card1(crd);
			is >> tmp;
			move.set_f_move_dest1(static_cast<std::uint8_t>(tmp - 1));
			move.set_f_move_card2(Card::None);
			move.set_f_move_dest2(0);
			return is;
		} else {
			Exceptions::wronginput();
		}
	} else if (leadingChar == 'd') {
		move.set_as_d_move();
		Card crd{};
		int tmp{};
		is >> crd;
		move.set_d1_move_card(crd);
		is >> tmp;
		move.set_d1_move_dest(static_cast<std::uint8_t>(tmp - 1));
		is >> crd;
		move.set_d2_move_card(crd);
		is >> tmp;
		move.set_d2_move_dest(static_cast<std::uint8_t>(tmp - 1));
		is >> crd;
		move.set_d3_move_card(crd);
		is >> tmp;
		move.set_d3_move_dest(static_cast<std::uint8_t>(tmp - 1));
		is >> crd;
		move.set_d4_move_card(crd);
		is >> tmp;
		move.set_d4_move_dest(static_cast<std::uint8_t>(tmp - 1));
		is >> crd;
		move.set_d5_move_card(crd);
		is >> tmp;
		move.set_d5_move_dest(static_cast<std::uint8_t>(tmp - 1));
		return is;
	}

	return is;
}


std::size_t hash(Move m) noexcept {
	if constexpr (std::is_same_v<std::size_t, std::uint32_t>) {
		return static_cast<std::size_t>(m.m_data ^ (m.m_data >> 32));
	} else if constexpr (std::is_same_v<std::size_t, std::uint64_t>) {
		return m.m_data;
	} else {
		static_assert(std::disjunction_v<std::is_same<std::size_t, std::uint64_t>, std::is_same<std::size_t, std::uint32_t>>);
	}
}

std::size_t std::hash<Move>::operator()(const Move& move) const noexcept {
	return ::hash(move);
}

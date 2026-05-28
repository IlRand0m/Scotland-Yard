#include "pch.h"
#include "HelperMove.h"
#include <intrin.h>
#include <ostream>
#include <istream>

std::ostream& operator<<(std::ostream& os, const ArenaMove& move) {
	if (move.isFugMove) {
		os << 'f';
		if (move.isFugDoubleMove) {
			os << '1';
			switch (move.fCard1) {
			case 1:
				os << "Tax";
				break;
			case 2:
				os << "Bus";
				break;
			case 3:
				os << "Und";
				break;
			case 4:
				os << "Bla";
				break;
			default:
				break;
			}
			os << +move.fTo1;
			switch (move.fCard2) {
			case 1:
				os << "Tax";
				break;
			case 2:
				os << "Bus";
				break;
			case 3:
				os << "Und";
				break;
			case 4:
				os << "Bla";
				break;
			default:
				break;
			}
			os << +move.fTo2;
			return os;
		} else {
			os << '0';
			switch (move.fCard1) {
			case 1:
				os << "Tax";
				break;
			case 2:
				os << "Bus";
				break;
			case 3:
				os << "Und";
				break;
			case 4:
				os << "Bla";
				break;
			default:
				break;
			}
			os << +move.fTo1;
			return os;
		}
	} else {
		os << 'd';
		switch (move.d1card) {
		case 1:
			os << "Tax";
			break;
		case 2:
			os << "Bus";
			break;
		case 3:
			os << "Und";
			break;
		default:
			os << "Non";
			break;
		}
		os << +move.d1to;
		switch (move.d2card) {
		case 1:
			os << "Tax";
			break;
		case 2:
			os << "Bus";
			break;
		case 3:
			os << "Und";
			break;
		default:
			os << "Non";
			break;
		}
		os << +move.d2to;
		switch (move.d3card) {
		case 1:
			os << "Tax";
			break;
		case 2:
			os << "Bus";
			break;
		case 3:
			os << "Und";
			break;
		default:
			os << "Non";
			break;
		}
		os << +move.d3to;
		switch (move.d4card) {
		case 1:
			os << "Tax";
			break;
		case 2:
			os << "Bus";
			break;
		case 3:
			os << "Und";
			break;
		default:
			os << "Non";
			break;
		}
		os << +move.d4to;
		switch (move.d5card) {
		case 1:
			os << "Tax";
			break;
		case 2:
			os << "Bus";
			break;
		case 3:
			os << "Und";
			break;
		default:
			os << "Non";
			break;
		}
		os << +move.d5to;
		return os;
	}
}

int parse_card(std::istream& is) {
	char buf[3]{};
	is.read(buf, 3);
	std::string_view bufView{ buf, buf + 3 };
	if (bufView == "Non") {
		return 0;
	} else if (bufView == "Tax") {
		return 1;
	} else if (bufView == "Bus") {
		return 2;
	} else if (bufView == "Und") {
		return 3;
	} else if (bufView == "Bla") {
		return 4;
	} else if (bufView == "Dou") {
		return 5;
	}
	return 0;
}

std::istream& operator>>(std::istream& is, ArenaMove& move) {
	while (is.peek() == ' ') {
		is.ignore();
	}

	char leadingChar{};
	is >> leadingChar;
	if (leadingChar == 'f') {
		move.isFugMove = true;
		char doubleMoveFlag{};
		is >> doubleMoveFlag;
		if (doubleMoveFlag == '1') {
			move.isFugDoubleMove = true;
			int tmp{};
			move.fCard1 = static_cast<std::uint8_t>(parse_card(is));
			is >> tmp;
			move.fTo1 = static_cast<std::uint8_t>(tmp);
			move.fCard2 = static_cast<std::uint8_t>(parse_card(is));
			is >> tmp;
			move.fTo2 = static_cast<std::uint8_t>(tmp);
			return is;
		} else if (doubleMoveFlag == '0') {
			move.isFugDoubleMove = false;
			int tmp{};
			move.fCard1 = static_cast<std::uint8_t>(parse_card(is));
			is >> tmp;
			move.fTo1 = static_cast<std::uint8_t>(tmp);
			move.fCard2 = 0;
			move.fTo2 = 0;
			return is;
		}
	} else if (leadingChar == 'd') {
		move.isFugMove = false;
		int tmp{};
		move.d1card = static_cast<std::uint8_t>(parse_card(is));
		is >> tmp;
		move.d1to = static_cast<std::uint8_t>(tmp);
		move.d2card = static_cast<std::uint8_t>(parse_card(is));
		is >> tmp;
		move.d2to = static_cast<std::uint8_t>(tmp);
		move.d3card = static_cast<std::uint8_t>(parse_card(is));
		is >> tmp;
		move.d3to = static_cast<std::uint8_t>(tmp);
		move.d4card = static_cast<std::uint8_t>(parse_card(is));
		is >> tmp;
		move.d4to = static_cast<std::uint8_t>(tmp);
		move.d5card = static_cast<std::uint8_t>(parse_card(is));
		is >> tmp;
		move.d5to = static_cast<std::uint8_t>(tmp);
		return is;
	}

	return is;
}


EngineMove::EngineMove(std::uint8_t to, Card card) noexcept : m_data{ 0 } {
	set_f_move_dest1(to);
	set_f_move_card1(card);
	set_as_f_move();
}

EngineMove::EngineMove(std::uint8_t to1, Card card1, std::uint8_t to2, Card card2) noexcept : m_data{ 0 } {
	set_f_move_dest1(to1);
	set_f_move_card1(card1);
	set_f_move_dest2(to2);
	set_f_move_card2(card2);
	set_as_f_move();
}

EngineMove::EngineMove(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card) noexcept
	: EngineMove{ d1To, d1Card, d2To, d2Card, d3To, d3Card, 253, Card::None } {}

EngineMove::EngineMove(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card) noexcept
	: EngineMove{ d1To, d1Card, d2To, d2Card, d3To, d3Card, d4To, d4Card, 254, Card::None } {}

EngineMove::EngineMove(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card, std::uint8_t d5To, Card d5Card) noexcept : m_data{} {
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


bool EngineMove::is_null() const noexcept {
	return m_data == 0;
}

bool EngineMove::not_null() const noexcept {
	return !is_null();
}


bool EngineMove::is_fug_move() const noexcept {
#ifdef _MSC_VER
	const auto v = (*(reinterpret_cast<const unsigned char*>(&m_data) + 6)) & 128;
	return v == 0;
#else
	std::uint64_t v0 = m_data;
	v0 >>= 55;
	v0 &= 1;
	return v0 == 0;
#endif
}

bool EngineMove::fug_is_double() const noexcept {
	return fug_card2() != Card::None;
}

std::uint8_t EngineMove::fug_to1() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<std::uint8_t>(_bextr_u64(m_data, 0, 8));
#else
	return static_cast<std::uint8_t>(_bextr_u32(static_cast<std::uint32_t>(m_data), 0, 8));
#endif
}

std::uint8_t EngineMove::fug_to2() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<std::uint8_t>(_bextr_u64(m_data, 8, 8));
#else
	return static_cast<std::uint8_t>(_bextr_u32(static_cast<std::uint32_t>(m_data), 8, 8));
#endif
}

Card EngineMove::fug_card1() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<Card>(_bextr_u64(m_data, 16, 3));
#else
	return static_cast<Card>(_bextr_u32(static_cast<std::uint32_t>(m_data), 16, 3));
#endif
}

Card EngineMove::fug_card2() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<Card>(_bextr_u64(m_data, 19, 3));
#else
	return static_cast<Card>(_bextr_u32(static_cast<std::uint32_t>(m_data), 19, 3));
#endif
}


std::uint8_t EngineMove::det1_to() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<std::uint8_t>(_bextr_u64(m_data, 0, 8));
#else
	return static_cast<std::uint8_t>(_bextr_u32(static_cast<std::uint32_t>(m_data), 0, 8));
#endif
}

std::uint8_t EngineMove::det2_to() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<std::uint8_t>(_bextr_u64(m_data, 8, 8));
#else
	return static_cast<std::uint8_t>(_bextr_u32(static_cast<std::uint32_t>(m_data), 8, 8));
#endif
}

std::uint8_t EngineMove::det3_to() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<std::uint8_t>(_bextr_u64(m_data, 16, 8));
#else
	return static_cast<std::uint8_t>(_bextr_u32(static_cast<std::uint32_t>(m_data), 16, 8));
#endif
}

std::uint8_t EngineMove::det4_to() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<std::uint8_t>(_bextr_u64(m_data, 24, 8));
#else
	return static_cast<std::uint8_t>(_bextr_u32(static_cast<std::uint32_t>(m_data), 24, 8));
#endif
}

std::uint8_t EngineMove::det5_to() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<std::uint8_t>(_bextr_u64(m_data, 32, 8));
#else
	return static_cast<std::uint8_t>(_bextr_u32(*(reinterpret_cast<const std::uint32_t*>(&m_data) + 1), 0, 8));
#endif
}


Card EngineMove::det1_card() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<Card>(_bextr_u64(m_data, 40, 2));
#else
	return static_cast<Card>(_bextr_u32(*(reinterpret_cast<const std::uint32_t*>(&m_data) + 1), 8, 2));
#endif
}

Card EngineMove::det2_card() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<Card>(_bextr_u64(m_data, 42, 2));
#else
	return static_cast<Card>(_bextr_u32(*(reinterpret_cast<const std::uint32_t*>(&m_data) + 1), 10, 2));
#endif
}

Card EngineMove::det3_card() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<Card>(_bextr_u64(m_data, 44, 2));
#else
	return static_cast<Card>(_bextr_u32(*(reinterpret_cast<const std::uint32_t*>(&m_data) + 1), 12, 2));
#endif
}

Card EngineMove::det4_card() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<Card>(_bextr_u64(m_data, 46, 2));
#else
	return static_cast<Card>(_bextr_u32(*(reinterpret_cast<const std::uint32_t*>(&m_data) + 1), 14, 2));
#endif
}

Card EngineMove::det5_card() const noexcept {
#if SIZE_MAX == UINT64_MAX
	return static_cast<Card>(_bextr_u64(m_data, 48, 2));
#else
	return static_cast<Card>(_bextr_u32(*(reinterpret_cast<const std::uint32_t*>(&m_data) + 1), 16, 2));
#endif
}


template<>
std::uint8_t EngineMove::to<Player::D1>() const noexcept {
	return det1_to();
}

template<>
std::uint8_t EngineMove::to<Player::D2>() const noexcept {
	return det2_to();
}

template<>
std::uint8_t EngineMove::to<Player::D3>() const noexcept {
	return det3_to();
}

template<>
std::uint8_t EngineMove::to<Player::D4>() const noexcept {
	return det4_to();
}

template<>
std::uint8_t EngineMove::to<Player::D5>() const noexcept {
	return det5_to();
}


template<>
Card EngineMove::card<Player::D1>() const noexcept {
	return det1_card();
}

template<>
Card EngineMove::card<Player::D2>() const noexcept {
	return det2_card();
}

template<>
Card EngineMove::card<Player::D3>() const noexcept {
	return det3_card();
}

template<>
Card EngineMove::card<Player::D4>() const noexcept {
	return det4_card();
}

template<>
Card EngineMove::card<Player::D5>() const noexcept {
	return det5_card();
}


void EngineMove::clear() noexcept {
	m_data = 0;
}


void EngineMove::set_f_move_dest1(std::uint8_t to) noexcept {
	*reinterpret_cast<std::uint8_t*>(&m_data) = to;
}

void EngineMove::set_f_move_dest2(std::uint8_t to) noexcept {
	*(reinterpret_cast<std::uint8_t*>(&m_data) + 1) = to;
}

void EngineMove::set_f_move_card1(Card card) noexcept {
	const auto v = (~(static_cast<std::uint64_t>(0b111) << 16)) & m_data;
	m_data = v | (static_cast<std::uint64_t>(card) << 16);
}

void EngineMove::set_f_move_card2(Card card) noexcept {
	const auto v = (~(static_cast<std::uint64_t>(0b111) << 19)) & m_data;
	m_data = v | (static_cast<std::uint64_t>(card) << 19);
}

void EngineMove::set_as_f_move() noexcept {
#ifdef _MSC_VER
#if SIZE_MAX == UINT64_MAX
	_bittestandreset64(reinterpret_cast<long long*>(&m_data), 55);
#else
	_bittestandreset(reinterpret_cast<long*>(&m_data) + 1, 23);
#endif
#else
	* (reinterpret_cast<char*>(&m_data) + 6) &= ~128;
#endif
}


void EngineMove::set_d1_move_dest(std::uint8_t to) noexcept {
	*reinterpret_cast<std::uint8_t*>(&m_data) = to;
}

void EngineMove::set_d2_move_dest(std::uint8_t to) noexcept {
	*(reinterpret_cast<std::uint8_t*>(&m_data) + 1) = to;
}

void EngineMove::set_d3_move_dest(std::uint8_t to) noexcept {
	*(reinterpret_cast<std::uint8_t*>(&m_data) + 2) = to;
}

void EngineMove::set_d4_move_dest(std::uint8_t to) noexcept {
	*(reinterpret_cast<std::uint8_t*>(&m_data) + 3) = to;
}

void EngineMove::set_d5_move_dest(std::uint8_t to) noexcept {
	*(reinterpret_cast<std::uint8_t*>(&m_data) + 4) = to;
}

void EngineMove::set_d1_move_card(Card card) noexcept {
	const auto v = (~(static_cast<std::uint64_t>(0b11) << 40)) & m_data;
	m_data = v | (static_cast<std::uint64_t>(static_cast<std::underlying_type_t<Card>>(card) & 0b11) << 40);
}

void EngineMove::set_d2_move_card(Card card) noexcept {
	const auto v = (~(static_cast<std::uint64_t>(0b11) << 42)) & m_data;
	m_data = v | (static_cast<std::uint64_t>(static_cast<std::underlying_type_t<Card>>(card) & 0b11) << 42);
}

void EngineMove::set_d3_move_card(Card card) noexcept {
	const auto v = (~(static_cast<std::uint64_t>(0b11) << 44)) & m_data;
	m_data = v | (static_cast<std::uint64_t>(static_cast<std::underlying_type_t<Card>>(card) & 0b11) << 44);
}

void EngineMove::set_d4_move_card(Card card) noexcept {
	const auto v = (~(static_cast<std::uint64_t>(0b11) << 46)) & m_data;
	m_data = v | (static_cast<std::uint64_t>(static_cast<std::underlying_type_t<Card>>(card) & 0b11) << 46);
}

void EngineMove::set_d5_move_card(Card card) noexcept {
	const auto v = (~(static_cast<std::uint64_t>(0b11) << 48)) & m_data;
	m_data = v | (static_cast<std::uint64_t>(static_cast<std::underlying_type_t<Card>>(card) & 0b11) << 48);
}

void EngineMove::set_as_d_move() noexcept {
#ifdef _MSC_VER
#if SIZE_MAX == UINT64_MAX
	_bittestandset64(reinterpret_cast<long long*>(&m_data), 55);
#else
	_bittestandset(reinterpret_cast<long*>(&m_data) + 1, 23);
#endif
#else
	* (reinterpret_cast<char*>(&m_data) + 6) |= 128;
#endif
}

std::ostream& operator<<(std::ostream& os, const EngineMove& move) {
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
		switch (move.det1_card()) {
		case Card::None:
			os << +move.det1_to();
			break;
		default:
			os << move.det1_to() + 1;
			break;
		}
		os << move.det2_card();
		switch (move.det2_card()) {
		case Card::None:
			os << +move.det2_to();
			break;
		default:
			os << move.det2_to() + 1;
			break;
		}
		os << move.det3_card();
		switch (move.det3_card()) {
		case Card::None:
			os << +move.det3_to();
			break;
		default:
			os << move.det3_to() + 1;
			break;
		}
		os << move.det4_card();
		switch (move.det4_card()) {
		case Card::None:
			os << +move.det4_to();
			break;
		default:
			os << move.det4_to() + 1;
			break;
		}
		os << move.det5_card();
		switch (move.det5_card()) {
		case Card::None:
			os << +move.det5_to();
			break;
		default:
			os << move.det5_to() + 1;
			break;
		}
		return os;
	}
}

std::istream& operator>>(std::istream& is, EngineMove& move) {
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
		}
	} else if (leadingChar == 'd') {
		move.set_as_d_move();
		Card crd{};
		int tmp{};
		is >> crd;
		move.set_d1_move_card(crd);
		is >> tmp;
		move.set_d1_move_dest(static_cast<std::uint8_t>(std::max(tmp - 1, 0)));
		is >> crd;
		move.set_d2_move_card(crd);
		is >> tmp;
		move.set_d2_move_dest(static_cast<std::uint8_t>(std::max(tmp - 1, 0)));
		is >> crd;
		move.set_d3_move_card(crd);
		is >> tmp;
		move.set_d3_move_dest(static_cast<std::uint8_t>(std::max(tmp - 1, 0)));
		is >> crd;
		move.set_d4_move_card(crd);
		is >> tmp;
		move.set_d4_move_dest(static_cast<std::uint8_t>(std::max(tmp - 1, 0)));
		is >> crd;
		move.set_d5_move_card(crd);
		is >> tmp;
		move.set_d5_move_dest(static_cast<std::uint8_t>(std::max(tmp - 1, 0)));
		return is;
	}

	return is;
}

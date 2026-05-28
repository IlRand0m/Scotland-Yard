#include "pch.h"

#include "CheckedPosition.h"

#include <cstdint>

#include <algorithm>
#include <array>
#include <ostream>
#include <random>
#include <vector>

#include "Card.h"
#include "ConnectionsHelper.h"
#include "Field.h"
#include "MatchResult.h"
#include "Move.h"
#include "MoveGen.h"
#include "Player.h"


namespace {
	using namespace std;

	mt19937_64 re{ random_device{}() };

	static inline constexpr array<uint8_t, 18> StartLocations{ { 12, 25, 28, 33, 49, 52, 90, 93, 102, 111, 116, 131, 137, 140, 154, 173, 196, 197 } };
	static inline constexpr uint8_t LastPly = 47;

	struct DetInfo {
	public:
		std::uint8_t pos;
		std::uint8_t tax;
		std::uint8_t bus;
		std::uint8_t und;
	};

	constexpr bool operator<(const DetInfo& l, const DetInfo& r) noexcept {
		return l.pos < r.pos;
	}
}


CheckedPosition::CheckedPosition(RandomTag) {
	vector<uint8_t> possibleLocations{ StartLocations.begin(), StartLocations.end() };
	uniform_int_distribution distr{ size_t{0}, possibleLocations.size() - 1 };

	distr.param(uniform_int_distribution<size_t>::param_type{ 3, 5 });
	amntDets = static_cast<std::uint8_t>(distr(re));

	distr.param(uniform_int_distribution<size_t>::param_type{ 0, possibleLocations.size() - 1 });
	fPos = *std::next(possibleLocations.begin(), distr(re));
	erase(possibleLocations, fPos);

	distr.param(uniform_int_distribution<size_t>::param_type{ 0, possibleLocations.size() - 1 });
	d1Pos = *std::next(possibleLocations.begin(), distr(re));
	erase(possibleLocations, d1Pos);

	distr.param(uniform_int_distribution<size_t>::param_type{ 0, possibleLocations.size() - 1 });
	d2Pos = *std::next(possibleLocations.begin(), distr(re));
	erase(possibleLocations, d2Pos);

	distr.param(uniform_int_distribution<size_t>::param_type{ 0, possibleLocations.size() - 1 });
	d3Pos = *std::next(possibleLocations.begin(), distr(re));
	erase(possibleLocations, d3Pos);

	if (amntDets > 3) {
		distr.param(uniform_int_distribution<size_t>::param_type{ 0, possibleLocations.size() - 1 });
		d4Pos = *std::next(possibleLocations.begin(), distr(re));
		erase(possibleLocations, d4Pos);
	} else {
		d4Pos = 253;
	}

	if (amntDets > 4) {
		distr.param(uniform_int_distribution<size_t>::param_type{ 0, possibleLocations.size() - 1 });
		d5Pos = *std::next(possibleLocations.begin(), distr(re));
		erase(possibleLocations, d5Pos);
	} else {
		d5Pos = 254;
	}

	fTax = 4;
	fBus = 3;
	fUnd = 3;
	fBla = amntDets;
	fDou = 2;

	d1Tax = 10;
	d1Bus = 8;
	d1Und = 4;

	d2Tax = 10;
	d2Bus = 8;
	d2Und = 4;

	d3Tax = 10;
	d3Bus = 8;
	d3Und = 4;

	if (amntDets > 3) {
		d4Tax = 10;
		d4Bus = 8;
		d4Und = 4;
	} else {
		d4Tax = 0;
		d4Bus = 0;
		d4Und = 0;
	}

	if (amntDets > 4) {
		d5Tax = 10;
		d5Bus = 8;
		d5Und = 4;
	} else {
		d5Tax = 0;
		d5Bus = 0;
		d5Und = 0;
	}

	ply = 0;

	state = MatchResult::Ongoing;
}

void CheckedPosition::do_move(Move move) {
	bool moveFound{ false };
	for (Move m : MoveGen::moves(*this)) {
		if (move.isFugMove) {
			if (move.isFugDoubleMove) {
				const bool c1 = move.fCard1 == m.fCard1;
				const bool t1 = move.fTo1 == m.fTo1;
				const bool c2 = move.fCard2 == m.fCard2;
				const bool t2 = move.fTo2 == m.fTo2;
				const bool found = c1
					&& t1
					&& c2
					&& t2;
				moveFound = found;
			} else {
				const bool c1 = move.fCard1 == m.fCard1;
				const bool t1 = move.fTo1 == m.fTo1;
				const bool found = c1 && t1;
				moveFound = found;
			}
		} else {
			switch (amntDets) {
			case 3:
			{
				const bool c1 = move.d1card == m.d1card;
				const bool t1 = move.d1to == m.d1to;
				const bool c2 = move.d2card == m.d2card;
				const bool t2 = move.d2to == m.d2to;
				const bool c3 = move.d3card == m.d3card;
				const bool t3 = move.d3to == m.d3to;
				const bool found = c1
					&& t1
					&& c2
					&& t2
					&& c3
					&& t3;
				moveFound = found;
			}
			break;
			case 4:
			{
				const bool c1 = move.d1card == m.d1card;
				const bool t1 = move.d1to == m.d1to;
				const bool c2 = move.d2card == m.d2card;
				const bool t2 = move.d2to == m.d2to;
				const bool c3 = move.d3card == m.d3card;
				const bool t3 = move.d3to == m.d3to;
				const bool c4 = move.d4card == m.d4card;
				const bool t4 = move.d4to == m.d4to;
				const bool found = c1
					&& t1
					&& c2
					&& t2
					&& c3
					&& t3
					&& c4
					&& t4;
				moveFound = found;
			}
				break;
			case 5:
			{
				const bool c1 = move.d1card == m.d1card;
				const bool t1 = move.d1to == m.d1to;
				const bool c2 = move.d2card == m.d2card;
				const bool t2 = move.d2to == m.d2to;
				const bool c3 = move.d3card == m.d3card;
				const bool t3 = move.d3to == m.d3to;
				const bool c4 = move.d4card == m.d4card;
				const bool t4 = move.d4to == m.d4to;
				const bool c5 = move.d5card == m.d5card;
				const bool t5 = move.d5to == m.d5to;
				const bool found = c1
					&& t1
					&& c2
					&& t2
					&& c3
					&& t3
					&& c4
					&& t4
					&& c5
					&& t5;
				moveFound = found;
			}
				break;
			default:
				break;
			}
		}
		if (moveFound) {
			break;
		}
	}
	if (!moveFound) {
		__debugbreak();
		throw std::exception{};
	}

	move.isFugMove ? do_fug_move(move) : do_det_move(move);
}

CheckedPosition::operator bool() const {
	return state == MatchResult::Ongoing;
}

MatchResult CheckedPosition::result() const {
	return state;
}

bool CheckedPosition::is_tf() const {
	return !(ply % 2);
}

std::uint8_t CheckedPosition::amount_dets() const noexcept {
	return amntDets;
}

std::uint8_t CheckedPosition::pos(Player p) const {
	switch (p) {
	case Player::F:
		return fPos;
	case Player::D1:
		return d1Pos;
	case Player::D2:
		return d2Pos;
	case Player::D3:
		return d3Pos;
	case Player::D4:
		return d4Pos;
	case Player::D5:
		return d5Pos;
	default:
		break;
	}
	__debugbreak();
	throw std::exception{};
}

bool CheckedPosition::has(Player p, Card c) const {
	return card(p, c) != 0;
}

std::uint8_t CheckedPosition::card(Player p, Card c) const {
	switch (p) {
	case Player::F:
		switch (c) {
		case Card::Taxi:
			return fTax;
		case Card::Bus:
			return fBus;
		case Card::Underground:
			return fUnd;
		case Card::Black:
			return fBla;
		case Card::Double:
			return fDou;
		default:
			break;
		}
		break;
	case Player::D1:
		switch (c) {
		case Card::Taxi:
			return d1Tax;
		case Card::Bus:
			return d1Bus;
		case Card::Underground:
			return d1Und;
		default:
			break;
		}
		break;
	case Player::D2:
		switch (c) {
		case Card::Taxi:
			return d2Tax;
		case Card::Bus:
			return d2Bus;
		case Card::Underground:
			return d2Und;
		default:
			break;
		}
		break;
	case Player::D3:
		switch (c) {
		case Card::Taxi:
			return d3Tax;
		case Card::Bus:
			return d3Bus;
		case Card::Underground:
			return d3Und;
		default:
			break;
		}
		break;
	case Player::D4:
		switch (c) {
		case Card::Taxi:
			return d4Tax;
		case Card::Bus:
			return d4Bus;
		case Card::Underground:
			return d4Und;
		default:
			break;
		}
		break;
	case Player::D5:
		switch (c) {
		case Card::Taxi:
			return d5Tax;
		case Card::Bus:
			return d5Bus;
		case Card::Underground:
			return d5Und;
		default:
			break;
		}
		break;
	default:
		break;
	}
	__debugbreak();
	throw std::exception{};
}

std::array<std::uint8_t, 5> CheckedPosition::get_d_pos() const {
	return { d1Pos, d2Pos, d3Pos, d4Pos, d5Pos };
}

std::array<std::uint8_t, 3> CheckedPosition::get_d_pos_3() const {
	return { d1Pos, d2Pos, d3Pos };
}

std::array<std::uint8_t, 4> CheckedPosition::get_d_pos_4() const {
	return { d1Pos, d2Pos, d3Pos, d4Pos };
}

std::array<std::uint8_t, 5> CheckedPosition::get_d_pos_5() const {
	return { d1Pos, d2Pos, d3Pos, d4Pos, d5Pos };
}

std::array<std::uint8_t, 4> CheckedPosition::get_f_card_arr() const {
	return { fTax, fBus, fUnd, fBla };
}

std::array<std::array<bool, 3>, 3> CheckedPosition::get_d3_has_card_mat() const {
	return { { { d1Tax != 0, d1Bus != 0, d1Und != 0 }, { d2Tax != 0, d2Bus != 0, d2Und != 0 }, { d3Tax != 0, d3Bus != 0, d3Und != 0 } } };
}

std::array<std::array<bool, 3>, 4> CheckedPosition::get_d4_has_card_mat() const {
	return { { { d1Tax != 0, d1Bus != 0, d1Und != 0 }, { d2Tax != 0, d2Bus != 0, d2Und != 0 }, { d3Tax != 0, d3Bus != 0, d3Und != 0 }, { d4Tax != 0, d4Bus != 0, d4Und != 0 } } };
}

std::array<std::array<bool, 3>, 5> CheckedPosition::get_d5_has_card_mat() const {
	return { { { d1Tax != 0, d1Bus != 0, d1Und != 0 }, { d2Tax != 0, d2Bus != 0, d2Und != 0 }, { d3Tax != 0, d3Bus != 0, d3Und != 0 }, { d4Tax != 0, d4Bus != 0, d4Und != 0 }, { d5Tax != 0, d5Bus != 0, d5Und != 0 } } };
}

std::array<std::array<Board::ConnectionsHelper, 3>, 3> CheckedPosition::get_d3_conn_mat() const {
	return { {
		{ Board::Field{d1Pos}.connections<Card::Taxi>(), Board::Field{d1Pos}.connections<Card::Bus>(), Board::Field{d1Pos}.connections<Card::Underground>() },
		{ Board::Field{d2Pos}.connections<Card::Taxi>(), Board::Field{d2Pos}.connections<Card::Bus>(), Board::Field{d2Pos}.connections<Card::Underground>() },
		{ Board::Field{d3Pos}.connections<Card::Taxi>(), Board::Field{d3Pos}.connections<Card::Bus>(), Board::Field{d3Pos}.connections<Card::Underground>() }
		} };
}

std::array<std::array<Board::ConnectionsHelper, 3>, 4> CheckedPosition::get_d4_conn_mat() const {
	return { {
		{ Board::Field{d1Pos}.connections<Card::Taxi>(), Board::Field{d1Pos}.connections<Card::Bus>(), Board::Field{d1Pos}.connections<Card::Underground>() },
		{ Board::Field{d2Pos}.connections<Card::Taxi>(), Board::Field{d2Pos}.connections<Card::Bus>(), Board::Field{d2Pos}.connections<Card::Underground>() },
		{ Board::Field{d3Pos}.connections<Card::Taxi>(), Board::Field{d3Pos}.connections<Card::Bus>(), Board::Field{d3Pos}.connections<Card::Underground>() },
		{ Board::Field{d4Pos}.connections<Card::Taxi>(), Board::Field{d4Pos}.connections<Card::Bus>(), Board::Field{d4Pos}.connections<Card::Underground>() }
		} };
}

std::array<std::array<Board::ConnectionsHelper, 3>, 5> CheckedPosition::get_d5_conn_mat() const {
	return { {
		{ Board::Field{d1Pos}.connections<Card::Taxi>(), Board::Field{d1Pos}.connections<Card::Bus>(), Board::Field{d1Pos}.connections<Card::Underground>() },
		{ Board::Field{d2Pos}.connections<Card::Taxi>(), Board::Field{d2Pos}.connections<Card::Bus>(), Board::Field{d2Pos}.connections<Card::Underground>() },
		{ Board::Field{d3Pos}.connections<Card::Taxi>(), Board::Field{d3Pos}.connections<Card::Bus>(), Board::Field{d3Pos}.connections<Card::Underground>() },
		{ Board::Field{d4Pos}.connections<Card::Taxi>(), Board::Field{d4Pos}.connections<Card::Bus>(), Board::Field{d4Pos}.connections<Card::Underground>() },
		{ Board::Field{d5Pos}.connections<Card::Taxi>(), Board::Field{d5Pos}.connections<Card::Bus>(), Board::Field{d5Pos}.connections<Card::Underground>() }
		} };
}

void CheckedPosition::do_fug_move(Move move) {
	move.isFugDoubleMove ? do_fug_double_move(move) : do_fug_single_move(move);
	canonize();
	update_state_after_fug();
}

void CheckedPosition::do_fug_single_move(Move move) {
	fPos = move.fTo1;
	const auto card{ move.fCard1 };
	switch (card) {
	case 1:
		--fTax;
		break;
	case 2:
		--fBus;
		break;
	case 3:
		--fUnd;
		break;
	case 4:
		--fBla;
		break;
	case 0:
	case 5:
	default:
		__debugbreak();
		throw std::exception{};
	}
	++ply;
}

void CheckedPosition::do_fug_double_move(Move move) {
	fPos = move.fTo2;
	--fDou;
	const auto card1{ move.fCard1 };
	switch (card1) {
	case 1:
		--fTax;
		break;
	case 2:
		--fBus;
		break;
	case 3:
		--fUnd;
		break;
	case 4:
		--fBla;
		break;
	case 0:
	case 5:
	default:
		__debugbreak();
		throw std::exception{};
	}
	const auto card2{ move.fCard2 };
	switch (card2) {
	case 1:
		--fTax;
		break;
	case 2:
		--fBus;
		break;
	case 3:
		--fUnd;
		break;
	case 4:
		--fBla;
		break;
	case 0:
	case 5:
	default:
		__debugbreak();
		throw std::exception{};
	}
	ply += 3;
}

void CheckedPosition::update_state_after_fug() {
	if (ply >= LastPly) {
		state = MatchResult::FugEscaped;
		return;
	}
	if (MoveGen::no_moves(*this)) {
		state = MatchResult::DetNoMoves;
		return;
	}
}

void CheckedPosition::do_det_move(Move move) {
	++ply;

	if (move.d1card != 0) {
		d1Pos = move.d1to;
		switch (move.d1card) {
		case 1:
			--d1Tax;
			++fTax;
			break;
		case 2:
			--d1Bus;
			++fBus;
			break;
		case 3:
			--d1Und;
			++fUnd;
			break;
		case 4:
		case 0:
		case 5:
		default:
			__debugbreak();
			throw std::exception{};
		}
	}

	if (move.d2card != 0) {
		d2Pos = move.d2to;
		switch (move.d2card) {
		case 1:
			--d2Tax;
			++fTax;
			break;
		case 2:
			--d2Bus;
			++fBus;
			break;
		case 3:
			--d2Und;
			++fUnd;
			break;
		case 4:
		case 0:
		case 5:
		default:
			__debugbreak();
			throw std::exception{};
		}
	}

	if (move.d3card != 0) {
		d3Pos = move.d3to;
		switch (move.d3card) {
		case 1:
			--d3Tax;
			++fTax;
			break;
		case 2:
			--d3Bus;
			++fBus;
			break;
		case 3:
			--d3Und;
			++fUnd;
			break;
		case 4:
		case 0:
		case 5:
		default:
			__debugbreak();
			throw std::exception{};
		}
	}

	if (move.d4card != 0) {
		d4Pos = move.d4to;
		switch (move.d4card) {
		case 1:
			--d4Tax;
			++fTax;
			break;
		case 2:
			--d4Bus;
			++fBus;
			break;
		case 3:
			--d4Und;
			++fUnd;
			break;
		case 4:
		case 0:
		case 5:
		default:
			__debugbreak();
			throw std::exception{};
		}
	}

	if (move.d5card != 0) {
		d5Pos = move.d5to;
		switch (move.d5card) {
		case 1:
			--d5Tax;
			++fTax;
			break;
		case 2:
			--d5Bus;
			++fBus;
			break;
		case 3:
			--d5Und;
			++fUnd;
			break;
		case 4:
		case 0:
		case 5:
		default:
			__debugbreak();
			throw std::exception{};
		}
	}

	canonize();
	update_state_after_det();
}

void CheckedPosition::update_state_after_det() {
	if (fPos == d1Pos || fPos == d2Pos || fPos == d3Pos || fPos == d4Pos || fPos == d5Pos) {
		state = MatchResult::DetCaughtFug;
		return;
	}
	if (MoveGen::no_moves(*this)) {
		state = MatchResult::FugNoMoves;
		return;
	}
	if (ply >= LastPly) {
		state = MatchResult::FugEscaped;
		return;
	}
}

void CheckedPosition::canonize() noexcept {
	std::array<DetInfo, 5> dets{};
	dets.at(0) = { d1Pos, d1Tax, d1Bus, d1Und };
	dets.at(1) = { d2Pos, d2Tax, d2Bus, d2Und };
	dets.at(2) = { d3Pos, d3Tax, d3Bus, d3Und };
	dets.at(3) = { d4Pos, d4Tax, d4Bus, d4Und };
	dets.at(4) = { d5Pos, d5Tax, d5Bus, d5Und };

	std::sort(dets.begin(), dets.end());

	d1Pos = dets.at(0).pos;
	d1Tax = dets.at(0).tax;
	d1Bus = dets.at(0).bus;
	d1Und = dets.at(0).und;

	d2Pos = dets.at(1).pos;
	d2Tax = dets.at(1).tax;
	d2Bus = dets.at(1).bus;
	d2Und = dets.at(1).und;

	d3Pos = dets.at(2).pos;
	d3Tax = dets.at(2).tax;
	d3Bus = dets.at(2).bus;
	d3Und = dets.at(2).und;

	d4Pos = dets.at(3).pos;
	d4Tax = dets.at(3).tax;
	d4Bus = dets.at(3).bus;
	d4Und = dets.at(3).und;

	d5Pos = dets.at(4).pos;
	d5Tax = dets.at(4).tax;
	d5Bus = dets.at(4).bus;
	d5Und = dets.at(4).und;
}

std::ostream& operator<<(std::ostream& os, const CheckedPosition& pos) {
	os << +pos.amntDets
		<< '/'
		<< +pos.ply
		<< '/'
		<< 1 + pos.fPos
		<< ' '
		<< +pos.fTax
		<< ' '
		<< +pos.fBus
		<< ' '
		<< +pos.fUnd
		<< ' '
		<< +pos.fBla
		<< ' '
		<< +pos.fDou
		<< '/';
	os << 1 + pos.d1Pos
		<< ' '
		<< +pos.d1Tax
		<< ' '
		<< +pos.d1Bus
		<< ' '
		<< +pos.d1Und
		<< '/';
	os << 1 + pos.d2Pos
		<< ' '
		<< +pos.d2Tax
		<< ' '
		<< +pos.d2Bus
		<< ' '
		<< +pos.d2Und
		<< '/';
	os << 1 + pos.d3Pos
		<< ' '
		<< +pos.d3Tax
		<< ' '
		<< +pos.d3Bus
		<< ' '
		<< +pos.d3Und
		<< '/';
	if (pos.amntDets > 3) {
		os << 1 + pos.d4Pos
			<< ' '
			<< +pos.d4Tax
			<< ' '
			<< +pos.d4Bus
			<< ' '
			<< +pos.d4Und
			<< '/';
	}
	if (pos.amntDets > 4) {
		os << 1 + pos.d5Pos
			<< ' '
			<< +pos.d5Tax
			<< ' '
			<< +pos.d5Bus
			<< ' '
			<< +pos.d5Und
			<< '/';
	}

	//this is only used with starting positions, i actually should add the alternative positions stuff here otherwise...
	for (std::uint8_t alt : StartLocations) {
		if (alt != pos.fPos && alt != pos.d1Pos && alt != pos.d2Pos && alt != pos.d3Pos && alt != pos.d4Pos && alt != pos.d5Pos) {
			os << 1 + alt << ' ';
		}
	}

	os << "/";

	return os;
}

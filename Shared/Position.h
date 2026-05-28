#pragma once
#if !defined(POSITION_ALTERNATIVES) && !defined(POSITION_OMNISCIENT)
#error "Position type was not defined"
#endif

#include <cstdint>

#include <array>
#include <iosfwd>

#include "Card.h"
#include "Player.h"
#include "State.h"

#ifdef POSITION_ALTERNATIVES
#include "AltPosBitset.h"
#endif


class ConnectionsHelper;
#ifdef POSITION_ALTERNATIVES
class AltPosHelper;
#endif
class Move;
class EvaluationAuxiliary;


class Position {
public:
	struct AskUserTag {};
	struct InitPosOnlyTag {};

	Position() noexcept;
	Position(const Position&) noexcept;
	Position(Position&&) noexcept;
	Position& operator=(const Position&) noexcept;
	Position& operator=(Position&&) noexcept;
	~Position() noexcept;

	explicit Position(AskUserTag, EvaluationAuxiliary& aux);
	explicit Position(InitPosOnlyTag, std::uint8_t fPos, std::uint8_t d1Pos, std::uint8_t d2Pos, std::uint8_t d3Pos);
	explicit Position(InitPosOnlyTag, std::uint8_t fPos, std::uint8_t d1Pos, std::uint8_t d2Pos, std::uint8_t d3Pos, std::uint8_t d4Pos);
	explicit Position(InitPosOnlyTag, std::uint8_t fPos, std::uint8_t d1Pos, std::uint8_t d2Pos, std::uint8_t d3Pos, std::uint8_t d4Pos, std::uint8_t d5Pos);
	explicit Position(std::istream& is);

	bool is_tf() const noexcept;

	template <Player>
	std::uint8_t pos() const noexcept = delete;
	template <>
	std::uint8_t pos<Player::F>() const noexcept;
	template <>
	std::uint8_t pos<Player::D1>() const noexcept;
	template <>
	std::uint8_t pos<Player::D2>() const noexcept;
	template <>
	std::uint8_t pos<Player::D3>() const noexcept;
	template <>
	std::uint8_t pos<Player::D4>() const noexcept;
	template <>
	std::uint8_t pos<Player::D5>() const noexcept;

	template <Player, Card>
	bool has() const noexcept = delete;
	template <>
	bool has<Player::F, Card::Taxi>() const noexcept;
	template <>
	bool has<Player::F, Card::Bus>() const noexcept;
	template <>
	bool has<Player::F, Card::Underground>() const noexcept;
	template <>
	bool has<Player::F, Card::Black>() const noexcept;
	template <>
	bool has<Player::F, Card::Double>() const noexcept;

	template <>
	bool has<Player::D1, Card::Taxi>() const noexcept;
	template <>
	bool has<Player::D1, Card::Bus>() const noexcept;
	template <>
	bool has<Player::D1, Card::Underground>() const noexcept;

	template <>
	bool has<Player::D2, Card::Taxi>() const noexcept;
	template <>
	bool has<Player::D2, Card::Bus>() const noexcept;
	template <>
	bool has<Player::D2, Card::Underground>() const noexcept;

	template <>
	bool has<Player::D3, Card::Taxi>() const noexcept;
	template <>
	bool has<Player::D3, Card::Bus>() const noexcept;
	template <>
	bool has<Player::D3, Card::Underground>() const noexcept;

	template <>
	bool has<Player::D4, Card::Taxi>() const noexcept;
	template <>
	bool has<Player::D4, Card::Bus>() const noexcept;
	template <>
	bool has<Player::D4, Card::Underground>() const noexcept;

	template <>
	bool has<Player::D5, Card::Taxi>() const noexcept;
	template <>
	bool has<Player::D5, Card::Bus>() const noexcept;
	template <>
	bool has<Player::D5, Card::Underground>() const noexcept;


	template <Player>
	bool has(Card card) const noexcept = delete;
	template <>
	bool has<Player::F>(Card card) const noexcept;
	template <>
	bool has<Player::D1>(Card card) const noexcept;
	template <>
	bool has<Player::D2>(Card card) const noexcept;
	template <>
	bool has<Player::D3>(Card card) const noexcept;
	template <>
	bool has<Player::D4>(Card card) const noexcept;
	template <>
	bool has<Player::D5>(Card card) const noexcept;


	template <Player, Card>
	std::uint8_t card() const noexcept = delete;

	template <>
	std::uint8_t card<Player::F, Card::Taxi>() const noexcept;
	template <>
	std::uint8_t card<Player::F, Card::Bus>() const noexcept;
	template <>
	std::uint8_t card<Player::F, Card::Underground>() const noexcept;
	template <>
	std::uint8_t card<Player::F, Card::Black>() const noexcept;
	template <>
	std::uint8_t card<Player::F, Card::Double>() const noexcept;

	template <>
	std::uint8_t card<Player::D1, Card::Taxi>() const noexcept;
	template <>
	std::uint8_t card<Player::D1, Card::Bus>() const noexcept;
	template <>
	std::uint8_t card<Player::D1, Card::Underground>() const noexcept;

	template <>
	std::uint8_t card<Player::D2, Card::Taxi>() const noexcept;
	template <>
	std::uint8_t card<Player::D2, Card::Bus>() const noexcept;
	template <>
	std::uint8_t card<Player::D2, Card::Underground>() const noexcept;

	template <>
	std::uint8_t card<Player::D3, Card::Taxi>() const noexcept;
	template <>
	std::uint8_t card<Player::D3, Card::Bus>() const noexcept;
	template <>
	std::uint8_t card<Player::D3, Card::Underground>() const noexcept;

	template <>
	std::uint8_t card<Player::D4, Card::Taxi>() const noexcept;
	template <>
	std::uint8_t card<Player::D4, Card::Bus>() const noexcept;
	template <>
	std::uint8_t card<Player::D4, Card::Underground>() const noexcept;

	template <>
	std::uint8_t card<Player::D5, Card::Taxi>() const noexcept;
	template <>
	std::uint8_t card<Player::D5, Card::Bus>() const noexcept;
	template <>
	std::uint8_t card<Player::D5, Card::Underground>() const noexcept;


	std::array<std::uint8_t, 4> get_f_card_arr() const noexcept;
	std::array<std::uint8_t, 3> get_d3_pos() const noexcept;
	std::array<std::uint8_t, 4> get_d4_pos() const noexcept;
	std::array<std::uint8_t, 5> get_d5_pos() const noexcept;
	std::array<std::uint8_t, 5> get_d_pos() const noexcept;
	template <std::uint8_t AmountDets> std::array<std::uint8_t, AmountDets> get_d_pos() const noexcept = delete;
	template <> std::array<std::uint8_t, 3> get_d_pos<3>() const noexcept;
	template <> std::array<std::uint8_t, 4> get_d_pos<4>() const noexcept;
	template <> std::array<std::uint8_t, 5> get_d_pos<5>() const noexcept;
	std::array<std::array<bool, 3>, 3> get_d3_has_card_mat() const noexcept;
	std::array<std::array<bool, 3>, 4> get_d4_has_card_mat() const noexcept;
	std::array<std::array<bool, 3>, 5> get_d5_has_card_mat() const noexcept;
	std::array<std::array<bool, 3>, 5> get_d_has_card_mat() const noexcept;
	std::array<std::array<ConnectionsHelper, 3>, 3> get_d3_conn_mat() const noexcept;
	std::array<std::array<ConnectionsHelper, 3>, 4> get_d4_conn_mat() const noexcept;
	std::array<std::array<ConnectionsHelper, 3>, 5> get_d5_conn_mat() const noexcept;
	std::array<std::array<ConnectionsHelper, 3>, 5> get_d_conn_mat() const noexcept;

	std::uint8_t get_ply() const noexcept;

	std::uint8_t det_amount() const noexcept;

#ifdef POSITION_ALTERNATIVES
	void assume_f_pos(std::uint8_t altPos) noexcept;
	AltPosHelper alt_pos() const noexcept;
	unsigned amount_possible_flocations() const noexcept;
	AltPosBitset get_alt_pos() const noexcept;
	void set_alt_pos(const AltPosBitset& altPos) noexcept;
	void clear_alt_pos() noexcept;
#endif

	bool is_finished() const noexcept;
	bool is_win_for_fug() const noexcept;
	bool is_win_for_det() const noexcept;

	Position do_move(Move move) const;
	Position do_move_precheck(Move move) const;
	Position do_null_move() const;

	State state() const noexcept;

	void clear() noexcept;

#ifdef POSITION_ALTERNATIVES
	friend class AltPosHelper;
	friend class AltPosConstIterator;
#endif

	friend struct std::hash<Position>;

	friend bool operator==(const Position& l, const Position& r) noexcept;
	friend bool operator!=(const Position& l, const Position& r) noexcept;
	friend bool operator<(const Position& l, const Position& r) noexcept;
	friend bool operator<=(const Position& l, const Position& r) noexcept;
	friend bool operator>(const Position& l, const Position& r) noexcept;
	friend bool operator>=(const Position& l, const Position& r) noexcept;

	friend std::istream& operator>>(std::istream& is, Position& pos);
	friend std::ostream& operator<<(std::ostream& os, const Position& pos);

private:
	State calc_current_state() const;

	Position do_fug_move(Move move) const;
	Position do_fug_single_move(Move move) const;
	Position do_fug_double_move(Move move) const;
	void update_state_after_fug();

	Position do_det_move(Move move) const;
	void update_state_after_det();

	void canonize() noexcept;

	friend class HashKey;
	friend class TableKey;

	std::uint8_t m_fPos = 0;
	std::uint8_t m_d1Pos = 0;
	std::uint8_t m_d2Pos = 0;
	std::uint8_t m_d3Pos = 0;
	std::uint8_t m_d4Pos = 0;
	std::uint8_t m_d5Pos = 0;

	std::uint8_t m_fTax = 0;
	std::uint8_t m_fBus = 0;
	std::uint8_t m_fUnd = 0;
	std::uint8_t m_fBla = 0;
	std::uint8_t m_fDou = 0;

	std::uint8_t m_d1Tax = 0;
	std::uint8_t m_d1Bus = 0;
	std::uint8_t m_d1Und = 0;

	std::uint8_t m_d2Tax = 0;
	std::uint8_t m_d2Bus = 0;
	std::uint8_t m_d2Und = 0;

	std::uint8_t m_d3Tax = 0;
	std::uint8_t m_d3Bus = 0;
	std::uint8_t m_d3Und = 0;

	std::uint8_t m_d4Tax = 0;
	std::uint8_t m_d4Bus = 0;
	std::uint8_t m_d4Und = 0;

	std::uint8_t m_d5Tax = 0;
	std::uint8_t m_d5Bus = 0;
	std::uint8_t m_d5Und = 0;

	std::uint8_t m_ply = 0;
	std::uint8_t m_amntDets = 0;

#ifdef POSITION_ALTERNATIVES
	AltPosBitset m_altPosBitset = {};
#endif

	State m_state = State::None;
};

bool operator==(const Position& l, const Position& r) noexcept;
bool operator!=(const Position& l, const Position& r) noexcept;
bool operator<(const Position& l, const Position& r) noexcept;
bool operator<=(const Position& l, const Position& r) noexcept;
bool operator>(const Position& l, const Position& r) noexcept;
bool operator>=(const Position& l, const Position& r) noexcept;

std::istream& operator>>(std::istream& is, Position& pos);
std::ostream& operator<<(std::ostream& os, const Position& pos);

namespace std {
	template <>
	struct hash<Position> {
	public:
		std::size_t operator()(const Position& pos) const noexcept;
	};
}

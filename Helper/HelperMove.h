#pragma once
#include <compare>
#include "Card.h"
#include "Player.h"


class ArenaMove {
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

std::ostream& operator<<(std::ostream& os, const ArenaMove& move);
std::istream& operator>>(std::istream& is, ArenaMove& move);


class EngineMove {
public:
	EngineMove() noexcept = default;
	constexpr EngineMove(const EngineMove&) noexcept = default;
	constexpr EngineMove(EngineMove&&) noexcept = default;
	constexpr EngineMove& operator=(const EngineMove&) noexcept = default;
	constexpr EngineMove& operator=(EngineMove&&) noexcept = default;
	~EngineMove() noexcept = default;
	EngineMove(std::uint8_t to, Card card) noexcept;
	EngineMove(std::uint8_t to1, Card card1, std::uint8_t to2, Card card2) noexcept;
	EngineMove(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card) noexcept;
	EngineMove(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card) noexcept;
	EngineMove(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card, std::uint8_t d5To, Card d5Card) noexcept;


	bool is_null() const noexcept;
	bool not_null() const noexcept;


	bool is_fug_move() const noexcept;
	bool fug_is_double() const noexcept;
	std::uint8_t fug_to1() const noexcept;
	std::uint8_t fug_to2() const noexcept;
	Card fug_card1() const noexcept;
	Card fug_card2() const noexcept;


	std::uint8_t det1_to() const noexcept;
	std::uint8_t det2_to() const noexcept;
	std::uint8_t det3_to() const noexcept;
	std::uint8_t det4_to() const noexcept;
	std::uint8_t det5_to() const noexcept;


	Card det1_card() const noexcept;
	Card det2_card() const noexcept;
	Card det3_card() const noexcept;
	Card det4_card() const noexcept;
	Card det5_card() const noexcept;


	template<Player>
	std::uint8_t to() const noexcept = delete;
	template<>
	std::uint8_t to<Player::D1>() const noexcept;
	template<>
	std::uint8_t to<Player::D2>() const noexcept;
	template<>
	std::uint8_t to<Player::D3>() const noexcept;
	template<>
	std::uint8_t to<Player::D4>() const noexcept;
	template<>
	std::uint8_t to<Player::D5>() const noexcept;


	template<Player>
	Card card() const noexcept = delete;
	template<>
	Card card<Player::D1>() const noexcept;
	template<>
	Card card<Player::D2>() const noexcept;
	template<>
	Card card<Player::D3>() const noexcept;
	template<>
	Card card<Player::D4>() const noexcept;
	template<>
	Card card<Player::D5>() const noexcept;


	void clear() noexcept;


	friend auto operator<=>(const EngineMove&, const EngineMove&) noexcept = default;
	friend std::ostream& operator<<(std::ostream& os, const EngineMove& move);
	friend std::istream& operator>>(std::istream& is, EngineMove& move);
	friend void parse_det_move(std::istream& is, EngineMove& move);
	friend void parse_det_move(std::istream& is, Card c1, std::uint8_t t1, EngineMove& move);
	friend void parse_det_move(std::istream& is, Card c1, std::uint8_t t1, Card c2, std::uint8_t t2, EngineMove& move);
	friend struct std::hash<EngineMove>;

private:
	void set_f_move_dest1(std::uint8_t to) noexcept;
	void set_f_move_dest2(std::uint8_t to) noexcept;
	void set_f_move_card1(Card card) noexcept;
	void set_f_move_card2(Card card) noexcept;
	void set_as_f_move() noexcept;


	void set_d1_move_dest(std::uint8_t to) noexcept;
	void set_d2_move_dest(std::uint8_t to) noexcept;
	void set_d3_move_dest(std::uint8_t to) noexcept;
	void set_d4_move_dest(std::uint8_t to) noexcept;
	void set_d5_move_dest(std::uint8_t to) noexcept;
	void set_d1_move_card(Card card) noexcept;
	void set_d2_move_card(Card card) noexcept;
	void set_d3_move_card(Card card) noexcept;
	void set_d4_move_card(Card card) noexcept;
	void set_d5_move_card(Card card) noexcept;
	void set_as_d_move() noexcept;


	std::uint64_t m_data;
};

static_assert(std::is_trivial_v<EngineMove>);
static_assert(sizeof(EngineMove) == 8);
static_assert(alignof(EngineMove) == 8);

std::ostream& operator<<(std::ostream& os, const EngineMove& move);
std::istream& operator>>(std::istream& is, EngineMove& move);

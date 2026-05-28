#pragma once
#include <cstdint>
#include <iosfwd>

#include "Player.h"


enum class Card : std::uint8_t;
class MoveStorage;

//the main Move type
//note that identical moves may have multiple representations based on the amount of detectives and individual null movements
class Move {
public:
	struct NoneTag {};

	Move() noexcept;
	Move(const Move&) noexcept;
	Move(Move&&) noexcept;
	Move& operator=(const Move&) noexcept;
	Move& operator=(Move&&) noexcept;
	~Move() noexcept;
	explicit Move(NoneTag) noexcept;
	Move(const MoveStorage& o) noexcept;
	Move(std::uint8_t to) noexcept;//for faked alternative position assumption
	Move(std::uint8_t to, Card card) noexcept;
	Move(std::uint8_t to1, Card card1, std::uint8_t to2, Card card2) noexcept;
	Move(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card) noexcept;
	Move(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card) noexcept;
	Move(std::uint8_t d1To, Card d1Card, std::uint8_t d2To, Card d2Card, std::uint8_t d3To, Card d3Card, std::uint8_t d4To, Card d4Card, std::uint8_t d5To, Card d5Card) noexcept;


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


	unsigned det_amount_moving_dets() const noexcept;


	template <Player>
	std::uint8_t to() const noexcept;
	template <>
	std::uint8_t to<Player::D1>() const noexcept;
	template <>
	std::uint8_t to<Player::D2>() const noexcept;
	template <>
	std::uint8_t to<Player::D3>() const noexcept;
	template <>
	std::uint8_t to<Player::D4>() const noexcept;
	template <>
	std::uint8_t to<Player::D5>() const noexcept;


	template <Player>
	Card card() const noexcept;
	template <>
	Card card<Player::D1>() const noexcept;
	template <>
	Card card<Player::D2>() const noexcept;
	template <>
	Card card<Player::D3>() const noexcept;
	template <>
	Card card<Player::D4>() const noexcept;
	template <>
	Card card<Player::D5>() const noexcept;


	void clear() noexcept;


	friend bool operator==(Move l, Move r) noexcept;
	friend bool operator!=(Move l, Move r) noexcept;
	friend bool operator<(Move l, Move r) noexcept;
	friend bool operator<=(Move l, Move r) noexcept;
	friend bool operator>(Move l, Move r) noexcept;
	friend bool operator>=(Move l, Move r) noexcept;
	friend std::ostream& operator<<(std::ostream& os, const Move& move);
	friend std::istream& operator>>(std::istream& is, Move& move);
	friend std::size_t hash(Move move) noexcept;

private:
	void set_f_move_dest1(std::uint8_t to) noexcept;
	void set_f_move_dest2(std::uint8_t to) noexcept;
	void set_f_move_card1(Card card) noexcept;
	void set_f_move_card2(Card card) noexcept;
	void set_as_f_move() noexcept;
	void set_as_f_alt() noexcept;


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

bool operator==(Move l, Move r) noexcept;
bool operator!=(Move l, Move r) noexcept;
bool operator<(Move l, Move r) noexcept;
bool operator<=(Move l, Move r) noexcept;
bool operator>(Move l, Move r) noexcept;
bool operator>=(Move l, Move r) noexcept;

std::ostream& operator<<(std::ostream& os, const Move& move);
std::istream& operator>>(std::istream& is, Move& move);

std::size_t hash(Move move) noexcept;

namespace std {
	template <>
	class hash <Move> {
	public:
		size_t operator()(const Move& move) const noexcept;
	};
}

#pragma once
#include <cstdint>

#include <array>
#include <iosfwd>

#include "MatchResult.h"


struct Move;
enum class Player : std::uint8_t;
enum class Card : std::uint8_t;
namespace Board {
	class ConnectionsHelper;
}


class CheckedPosition {
public:
	struct RandomTag {};

	CheckedPosition(RandomTag);

	void do_move(Move move);
	operator bool() const;
	MatchResult result() const;

	friend std::ostream& operator<<(std::ostream& os, const CheckedPosition& pos);

	bool is_tf() const;
	std::uint8_t amount_dets() const noexcept;
	std::uint8_t pos(Player p) const;
	bool has(Player p, Card c) const;
	std::uint8_t card(Player p, Card c) const;
	std::array<std::uint8_t, 5> get_d_pos() const;
	std::array<std::uint8_t, 3> get_d_pos_3() const;
	std::array<std::uint8_t, 4> get_d_pos_4() const;
	std::array<std::uint8_t, 5> get_d_pos_5() const;
	std::array<std::uint8_t, 4> get_f_card_arr() const;
	std::array<std::array<bool, 3>, 3> get_d3_has_card_mat() const;
	std::array<std::array<bool, 3>, 4> get_d4_has_card_mat() const;
	std::array<std::array<bool, 3>, 5> get_d5_has_card_mat() const;
	std::array<std::array<Board::ConnectionsHelper, 3>, 3> get_d3_conn_mat() const;
	std::array<std::array<Board::ConnectionsHelper, 3>, 4> get_d4_conn_mat() const;
	std::array<std::array<Board::ConnectionsHelper, 3>, 5> get_d5_conn_mat() const;

private:
	void do_fug_move(Move move);
	void do_fug_single_move(Move move);
	void do_fug_double_move(Move move);
	void update_state_after_fug();

	void do_det_move(Move move);
	void update_state_after_det();

	void canonize() noexcept;


	std::uint8_t fPos;
	std::uint8_t d1Pos;
	std::uint8_t d2Pos;
	std::uint8_t d3Pos;
	std::uint8_t d4Pos;
	std::uint8_t d5Pos;

	std::uint8_t fTax;
	std::uint8_t fBus;
	std::uint8_t fUnd;
	std::uint8_t fBla;
	std::uint8_t fDou;

	std::uint8_t d1Tax;
	std::uint8_t d1Bus;
	std::uint8_t d1Und;

	std::uint8_t d2Tax;
	std::uint8_t d2Bus;
	std::uint8_t d2Und;

	std::uint8_t d3Tax;
	std::uint8_t d3Bus;
	std::uint8_t d3Und;

	std::uint8_t d4Tax;
	std::uint8_t d4Bus;
	std::uint8_t d4Und;

	std::uint8_t d5Tax;
	std::uint8_t d5Bus;
	std::uint8_t d5Und;

	std::uint8_t ply;
	std::uint8_t amntDets;

	MatchResult state;
};

std::ostream& operator<<(std::ostream& os, const CheckedPosition& pos);

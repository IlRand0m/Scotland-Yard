#pragma once
#include <vector>


class Move;
class Position;


namespace MoveGen::Det {
	std::vector<Move> moves(const Position& pos) noexcept;
	bool no_moves(const Position& pos) noexcept;
	bool is_legal(const Position& pos, Move move) noexcept;

	unsigned amount_dets_with_moves(const Position& pos);
	bool has_moves(const Position& pos, unsigned detIndex);
}

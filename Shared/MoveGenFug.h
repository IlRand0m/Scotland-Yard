#pragma once
#include <vector>


class Move;
class Position;


namespace MoveGen::Fug {
	std::vector<Move> moves(const Position& pos);
	bool no_moves(const Position& pos);
	bool is_legal(const Position& pos, Move move);
}

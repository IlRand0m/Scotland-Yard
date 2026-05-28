#include "pch.h"

#include "MoveGen.h"

#include <vector>

#include "Move.h"
#include "MoveGenDet.h"
#include "MoveGenFug.h"
#include "Position.h"


namespace MoveGen {
	std::vector<Move> moves(const Position& pos) {
		return pos.is_tf() ? Fug::moves(pos) : Det::moves(pos);
	}

	bool no_moves(const Position& pos) {
		return pos.is_tf() ? Fug::no_moves(pos) : Det::no_moves(pos);
	}

	bool is_legal(const Position& pos, Move move) {
		return pos.is_tf() ? Fug::is_legal(pos, move) : Det::is_legal(pos, move);
	}
}

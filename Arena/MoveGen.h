#pragma once
#include <vector>
class CheckedPosition;
struct Move;

namespace MoveGen {
	std::vector<Move> moves(const CheckedPosition& pos);
	bool no_moves(const CheckedPosition& pos);

	void set_amount_detectives_in_functions(std::uint8_t mode);
}

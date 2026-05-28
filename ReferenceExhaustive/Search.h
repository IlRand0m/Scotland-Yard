#pragma once
class Move;
class Position;
struct AdditionalState;

namespace Search {
	//void init();
	Move start_search(const Position& pos, int depth, AdditionalState& state);
	//void deinit();
}

#pragma once
#include <cstdint>


class SearchLimits;
class Value;
class Move;


namespace Search {
	std::uintmax_t default_ttHitAverage() noexcept;

	int stat_bonus(int d) noexcept;
	Value futility_margin(int d, bool noTtCutNode, bool improving, bool oppWorsening, std::int64_t statScore) noexcept;
	int futility_move_count(bool improving, int depth) noexcept;
	int risk_tolerance(Value v) noexcept;
	Value mated_in(int ply) noexcept;
	Value mate_in(int ply) noexcept;
	Value value_from_tt(Value v, int ply);
	Value value_to_tt(Value v, int ply);
}

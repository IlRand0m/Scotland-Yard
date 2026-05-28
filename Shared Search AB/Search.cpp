#include "pch.h"

#include "Search.h"

#include <cmath>
#include <cstdint>

#include <algorithm>

#include "ConditionCheck.h"
#include "Value.h"


namespace {
	static inline constexpr std::uintmax_t TtHitAverageWindow = 4096;
	static inline constexpr std::uintmax_t TtHitAverageResolution = 1024;
}

namespace Search {
	std::uintmax_t default_ttHitAverage() noexcept {
		return TtHitAverageWindow * TtHitAverageResolution / 2;
	}

	int stat_bonus(int d) noexcept {
		return std::min(336 * d - 547, 1561);
	}

	Value futility_margin(int d, bool noTtCutNode, bool improving, bool oppWorsening, std::int64_t statScore) noexcept {
		const std::int64_t futilityMult{ 105i64 - 23i64 * (noTtCutNode ? 1 : 0) };
		const std::int64_t improvingDeduction{ (improving ? 1 : 0) * futilityMult * 2 };
		const std::int64_t worseningDeduction{ (oppWorsening ? 1 : 0) * futilityMult / 3 };
		const std::int64_t statScoreAddition{ statScore / 335 };

		return futilityMult * d - improvingDeduction - worseningDeduction + statScoreAddition;
	}

	int futility_move_count(bool improving, int depth) noexcept {
		return improving ? (3 + depth * depth)
			: ((3 + depth * depth) / 2);
	}

	int risk_tolerance(Value v) noexcept {
		const double x{ static_cast<std::int64_t>(v) / 100000. };
		const double expx{ std::exp(x) };
		const double expxp1{ expx + 1 };
		const double result{ -expx * ((expx - 1) / (expxp1 * expxp1 * expxp1)) };
		return std::lround(1024 * result);
	}

	Value mated_in(int ply) noexcept {
		return -Values::Win + ply;
	}

	Value mate_in(int ply) noexcept {
		return Values::Win - ply;
	}

	Value value_from_tt(Value v, int ply) {
		if (not is_valid(v)) {
			return Values::None;
		}

		if (is_win(v)) {
			check(v != Values::Win, __FILE__, __LINE__);
			v -= ply;
			return v;
		}

		if (is_loss(v)) {
			check(v != -Values::Win, __FILE__, __LINE__);
			v += ply;
			return v;
		}

		return v;
	}

	Value value_to_tt(Value v, int ply) {
		check(is_valid(v), __FILE__, __LINE__);

		if (is_win(v)) {
			check(v < Values::Win - ply, __FILE__, __LINE__);
			v += ply;
			return v;
		}

		if (is_loss(v)) {
			check(v > -Values::Win + ply, __FILE__, __LINE__);
			v -= ply;
			return v;
		}

		return v;
	}
}

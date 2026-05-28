#include "pch.h"

#include "Search.h"

#include <cstdint>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <limits>
#include <ostream>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AdditionalState.h"
#include "AltPosBitset.h"
#include "AltPosHelper.h"
#include "AltPosIterator.h"
#include "ConditionCheck.h"
#include "Evaluation.h"
#include "Move.h"
#include "MoveGen.h"
#include "Player.h"
#include "Position.h"
#include "State.h"
#include "TableKey.h"
#include "Value.h"


#define ALT_AVG


namespace {
	//static inline constexpr int SerialDepth = 1;
	using value = std::int64_t;
	//static inline constexpr value zero{ 0 };
	static inline constexpr value win{ (std::numeric_limits<int>::max() / 2) - 1 };
	static inline constexpr value known_win{ win - 100i64 };
	static inline constexpr value infinite{ win + 1i64 };
	static inline constexpr value none{ std::numeric_limits<value>::min() };

	constexpr value value_from_tt(value v, int ply) noexcept {
		if (v == none) {
			return none;
		}

		if (v == infinite) {
			return infinite;
		}

		if (v == -infinite) {
			return -infinite;
		}

		if (v >= known_win) {
			return v - ply;
		}

		if (v <= -known_win) {
			return v + ply;
		}

		return v;
	}

	constexpr value value_to_tt(value v, int ply) noexcept {
		return  v >= known_win ? v + ply
			: v <= -known_win ? v - ply : v;
	}

	struct NodeEval {
	public:
		value atLeast = -infinite;
		value atMost = infinite;
	};

	class TT {
	public:
		NodeEval& query(const TableKey& key, bool& found) {
			auto [iter, created] = map.try_emplace(key, NodeEval{});
			found = not created;
			return iter->second;
		}

	private:
		std::unordered_map<TableKey, NodeEval> map = {};
	};

	struct Stats {
	public:
		std::uint64_t ttLookups{ 0 };
		std::uint64_t ttHits{ 0 };
		std::uint64_t ttCuts{ 0 };
		std::uint64_t ttCutsFA{ 0 };
		std::uint64_t ttCutsFB{ 0 };
		std::uint64_t ttCutsFC{ 0 };
		std::uint64_t ttCutsDA{ 0 };
		std::uint64_t ttCutsDB{ 0 };
		std::uint64_t ttCutsDC{ 0 };
		std::uint64_t leavesFinished{ 0 };
		std::uint64_t leavesEvaluated{ 0 };
		std::chrono::steady_clock::time_point last_output_time{ std::chrono::steady_clock::now() };
	};

	struct Aux {
	public:
		TT tt;
		Stats stats;
	};
	
	void output_tt_info(const Stats& stats);
	value search_d(const Position& pos, Aux& aux, AdditionalState& state, int depth, int maxDepth, const value alpha, const value beta);

	value search_f(const Position& pos, Aux& aux, AdditionalState& state, int depth, int maxDepth, const value alpha, const value beta) {
		check(-infinite <= alpha, __FILE__, __LINE__);
		check(alpha < beta, __FILE__, __LINE__);
		check(beta <= infinite, __FILE__, __LINE__);
		check(pos.is_tf(), __FILE__, __LINE__);

		const std::chrono::steady_clock::time_point currentTime{ std::chrono::steady_clock::now() };
		if (currentTime - aux.stats.last_output_time > std::chrono::seconds{ 1 }) {
			output_tt_info(aux.stats);
			aux.stats.last_output_time = currentTime;
		}

		if (pos.is_finished()) {
			switch (pos.state()) {
			case State::FugEscaped:
			case State::NoMovesForAllDets:
				++aux.stats.leavesFinished;
				return win - depth;
			case State::DetsCaughtFug:
			case State::NoMovesForFug:
				++aux.stats.leavesFinished;
				return -(win - depth);
			default:
				break;
			}
		}

		value workAlpha{ alpha };
		value workBeta{ beta };

		bool ttHit{ false };
		NodeEval& ttval{ aux.tt.query(TableKey{pos}, ttHit) };
		++aux.stats.ttLookups;
		if (ttHit) {
			++aux.stats.ttHits;
			const value ttAtLeast{ value_from_tt(ttval.atLeast, depth) };
			if (ttAtLeast >= beta) {
				++aux.stats.ttCuts;
				++aux.stats.ttCutsFB;
				return ttAtLeast;
			}
			const value ttAtMost{ value_from_tt(ttval.atMost, depth) };
			if (ttAtMost <= alpha) {
				++aux.stats.ttCuts;
				++aux.stats.ttCutsFA;
				return ttAtMost;
			}
			workAlpha = std::max(alpha, ttAtLeast);
			workBeta = std::min(beta, ttAtMost);
			if (workBeta <= workAlpha) {
				++aux.stats.ttCuts;
				++aux.stats.ttCutsFC;
				return workAlpha;
			}
		}

		if (depth >= maxDepth) {
			++aux.stats.leavesEvaluated;
			const std::int64_t eval{ static_cast<std::int64_t>(state.eval.eval_avg_dist_f(state.aux, pos)) };
			ttval.atMost = eval;
			ttval.atLeast = eval;
			return eval;
		}

		value bestValue{ none };
		for (const Move& move : MoveGen::moves(pos)) {
			const Position child{ pos.do_move(move) };
			const value eval{ -search_d(child, aux, state, depth + 1, maxDepth, -workBeta, -workAlpha) };
			if (bestValue == none || eval > bestValue) {
				bestValue = eval;

				if (eval > workAlpha) {
					workAlpha = eval;
					if (workAlpha >= workBeta) {
						break;
					}
				}
			}
		}

		check(bestValue != none, __FILE__, __LINE__);
		check(-win <= bestValue && bestValue <= win, __FILE__, __LINE__);

		if (bestValue <= alpha) {
			ttval.atMost = value_to_tt(alpha, depth);
		} else if (bestValue >= beta) {
			ttval.atLeast = value_to_tt(beta, depth);
		} else {
			ttval.atMost = value_to_tt(bestValue, depth);
			ttval.atLeast = value_to_tt(bestValue, depth);
		}

		return bestValue;
	}

	value search_d(const Position& pos, Aux& aux, AdditionalState& state, int depth, int maxDepth, const value alpha, const value beta) {
		check(-infinite <= alpha, __FILE__, __LINE__);
		check(alpha < beta, __FILE__, __LINE__);
		check(beta <= infinite, __FILE__, __LINE__);
		check(!pos.is_tf(), __FILE__, __LINE__);

		const std::chrono::steady_clock::time_point currentTime{ std::chrono::steady_clock::now() };
		if (currentTime - aux.stats.last_output_time > std::chrono::seconds{ 1 }) {
			output_tt_info(aux.stats);
			aux.stats.last_output_time = currentTime;
		}

		if (pos.is_finished()) {
			switch (pos.state()) {
			case State::FugEscaped:
			case State::NoMovesForAllDets:
				++aux.stats.leavesFinished;
				return -(win - depth);
			case State::DetsCaughtFug:
			case State::NoMovesForFug:
				++aux.stats.leavesFinished;
				return win - depth;
			default:
				break;
			}
		}

		value workAlpha{ alpha };
		value workBeta{ beta };

		bool ttHit{ false };
		NodeEval& ttval{ aux.tt.query(TableKey{pos}, ttHit) };
		++aux.stats.ttLookups;
		if (ttHit) {
			++aux.stats.ttHits;
			const value ttAtLeast{ value_from_tt(ttval.atLeast, depth) };
			if (ttAtLeast >= beta) {
				++aux.stats.ttCuts;
				++aux.stats.ttCutsDB;
				return ttAtLeast;
			}
			const value ttAtMost{ value_from_tt(ttval.atMost, depth) };
			if (ttAtMost <= alpha) {
				++aux.stats.ttCuts;
				++aux.stats.ttCutsDA;
				return ttAtMost;
			}
			workAlpha = std::max(alpha, ttAtLeast);
			workBeta = std::min(beta, ttAtMost);
			if (workBeta <= workAlpha) {
				++aux.stats.ttCuts;
				++aux.stats.ttCutsDC;
				return workAlpha;
			}
		}

		if (depth >= maxDepth) {
			++aux.stats.leavesEvaluated;
			const std::int64_t eval{ static_cast<std::int64_t>(state.eval.eval_avg_dist_d(state.aux, pos)) };
			ttval.atMost = eval;
			ttval.atLeast = eval;
			return eval;
		}

		value bestValue{ none };
		for (const Move& move : MoveGen::moves(pos)) {
			Position child{ pos.do_move(move) };
			value eval{ none };

#ifdef ALT_MIN
			value altPosBeta{ -workAlpha };
			const std::uint8_t actualPos{ child.pos<Player::F>() };
			const AltPosBitset actualAltPos{ child.get_alt_pos() };
			AltPosHelper altPosHelper{ child.alt_pos() };
			for (const std::uint8_t altPos : altPosHelper) {
				child.clear_alt_pos();
				child.assume_f_pos(altPos);
				const value subval{ -search_f(child, aux, state, depth + 1, maxDepth, -workBeta, altPosBeta) };
				if (eval == none or subval < eval) {
					eval = subval;

					if (subval < altPosBeta) {
						altPosBeta = subval;
						if (-workBeta >= altPosBeta) {
							break;
						}
					}
				}
			}
			child.assume_f_pos(actualPos);
			child.set_alt_pos(actualAltPos);
#endif
#ifdef ALT_AVG
			double acc{ 0 };
			int cnt{ 0 };
			const std::uint8_t actualPos{ child.pos<Player::F>() };
			const AltPosBitset actualAltPos{ child.get_alt_pos() };
			AltPosHelper altPosHelper{ child.alt_pos() };
			for (const std::uint8_t altPos : altPosHelper) {
				child.clear_alt_pos();
				child.assume_f_pos(altPos);

				const value subval{ -search_f(child, aux, state, depth + 1, maxDepth, -workBeta, -workAlpha) };

				acc += subval;
				cnt += 1;
			}

			eval = std::clamp(static_cast<value>(acc / cnt), -win, win);

			child.assume_f_pos(actualPos);
			child.set_alt_pos(actualAltPos);
#endif

			if (bestValue == none or eval > bestValue) {
				bestValue = eval;

				if (eval > workAlpha) {
					workAlpha = eval;
					if (workAlpha >= workBeta) {
						break;
					}
				}
			}
		}

		check(bestValue != none, __FILE__, __LINE__);
		check(-win <= bestValue && bestValue <= win, __FILE__, __LINE__);

		if (bestValue <= alpha) {
			ttval.atMost = value_to_tt(alpha, depth);
		} else if (bestValue >= beta) {
			ttval.atLeast = value_to_tt(beta, depth);
		} else {
			ttval.atMost = value_to_tt(bestValue, depth);
			ttval.atLeast = value_to_tt(bestValue, depth);
		}

		return bestValue;
	}

	void output_tt_info(const Stats& stats) {
		std::cout
			<< "info"
			<< " ttLookups " << stats.ttLookups
			<< " ttHits " << stats.ttHits
			<< " ttCuts " << stats.ttCuts
			<< " ttCutsFA " << stats.ttCutsFA
			<< " ttCutsFB " << stats.ttCutsFB
			<< " ttCutsFC " << stats.ttCutsFC
			<< " ttCutsDA " << stats.ttCutsDA
			<< " ttCutsDB " << stats.ttCutsDB
			<< " ttCutsDC " << stats.ttCutsDC
			<< " leavesFinished " << stats.leavesFinished
			<< " leavesEvaluated " << stats.leavesEvaluated
			<< std::endl;
	}

	struct MoveScore {
	public:
		Move move = Move{ Move::NoneTag{} };
		value score = 0;
	};

	constexpr bool operator<(const MoveScore& l, const MoveScore& r) noexcept {
		return l.score > r.score;
	}
}

namespace Search {
	Move start_search(const Position& pos, int depth, AdditionalState& state) {
		Aux aux{};
		std::vector<MoveScore> scores{};
		value bestValue{ none };
		Move bestMove{};
		if (pos.is_tf()) {
			for (const Move& move : MoveGen::moves(pos)) {
				const value eval{ -search_d(pos.do_move(move), aux, state, 1, depth, -infinite, infinite) };
				scores.emplace_back(move, eval);
				if (bestValue == none || eval > bestValue) {
					bestValue = eval;
					bestMove = move;
				}
			}
		} else {
			for (const Move& move : MoveGen::moves(pos)) {
				value altPosBeta{ infinite };
				value altPosEval{ none };
				Position child{ pos.do_move(move) };

				const std::uint8_t actualPos{ child.pos<Player::F>() };
				const AltPosBitset actualAltPos{ child.get_alt_pos() };
				AltPosHelper altPosHelper{ child.alt_pos() };
				for (const std::uint8_t altPos : altPosHelper) {
					child.clear_alt_pos();
					child.assume_f_pos(altPos);
					const value subval{ -search_f(child, aux, state, 1, depth, -infinite, altPosBeta) };
					if (altPosEval == none || subval < altPosEval) {
						altPosEval = subval;

						if (subval < altPosBeta) {
							altPosBeta = subval;
						}
					}
				}
				child.assume_f_pos(actualPos);
				child.set_alt_pos(actualAltPos);

				scores.emplace_back(move, altPosEval);
				if (bestValue == none || altPosEval > bestValue) {
					bestValue = altPosEval;
					bestMove = move;
				}
			}
		}
		std::sort(scores.begin(), scores.end());
		std::size_t movenumber{ 0 };
		for (const MoveScore& ms : scores) {
			std::cout << "info movenumber " << ++movenumber << ' ' << ms.move << ' ' << ms.score << '\n';
			if (movenumber == 5) {
				break;
			}
		}
		output_tt_info(aux.stats);
		return bestMove;
	}
}

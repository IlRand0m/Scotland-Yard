#include "pch.h"

#include "Worker.h"

#if !defined(POSITION_ALTERNATIVES) && !defined(POSITION_OMNISCIENT)
#error "Position type was not defined"
#endif
#if !defined(SEARCH_AB) && !defined(SEARCH_BNS)
#error "Search type was not defined"
#endif
#if !defined(TT_SINGLE) && !defined(TT_DUAL)
#error "Table type was not defined"
#endif

#include <cstdint>

#include <algorithm>
#include <array>
#include <atomic>
#include <memory>
#include <optional>
#include <utility>
#include <vector>
#include <tuple>
#include <limits>

#include <gsl/span>

#include "Bound.h"
#include "Card.h"
#include "ConditionCheck.h"
#include "ContinuationHistory.h"
#include "Depth.h"
#include "Evaluation.h"
#include "LowPlyHistory.h"
#include "Move.h"
#include "MovePick.h"
#include "NodeType.h"
#include "OmegaException.h"
#include "PVArr.h"
#include "Player.h"
#include "Position.h"
#include "ProbeResult.h"
#include "RootMove.h"
#include "Search.h"
#include "SearchStack.h"
#include "State.h"
#include "Statistic.h"
#include "ThreadPool.h"
#include "TranspositionTable.h"
#include "Value.h"
#include "pv_config.h"
#include "util.h"
#include "Tracing.h"
#include "Info.h"

#ifdef POSITION_ALTERNATIVES
#include "AltPosBitset.h"
#include "AltPosHelper.h"
#include "AltPosIterator.h"
#include "AltPosOrdered.h"
#endif

#define ALT_AVG


namespace {
	constexpr int StaticDepth = -100;
	constexpr int QuietDepthOffset = -50;

	[[noreturn]] void thr_finished_wrong_state(State s) {
		throw OmegaException{ "finished position had wrong finished state", s };
	}

	template <bool IsTF>
	Value eval_of_finished(const Position& pos, int ply);

	template <>
	Value eval_of_finished<true>(const Position& pos, int ply) {
		const State s{ pos.state() };
		check(s == State::FugEscaped or s == State::DetsCaughtFug or s == State::NoMovesForFug, __FILE__, __LINE__);
		switch (s) {
		case State::FugEscaped:
			return Values::Win - ply;
		case State::NoMovesForFug:
		case State::DetsCaughtFug:
			return -(Values::Win - ply);
		default:
			thr_finished_wrong_state(s);
		}
	}

	template <>
	Value eval_of_finished<false>(const Position& pos, int ply) {
		const State s{ pos.state() };
		check(s == State::FugEscaped or s == State::DetsCaughtFug or s == State::NoMovesForAllDets, __FILE__, __LINE__);
		switch (s) {
		case State::DetsCaughtFug:
			return Values::Win - ply;
		case State::NoMovesForAllDets:
		case State::FugEscaped://can happen if fug uses double card to skip last det move possible
			return -(Values::Win - ply);
		default:
			thr_finished_wrong_state(s);
		}
	}

	template <bool IsTF>
	Value get_static_eval(const Evaluation& eval, EvaluationAuxiliary& aux, const Position& pos) {
		return IsTF ? eval.eval_avg_dist_f(aux, pos) : eval.eval_avg_dist_d(aux, pos);
	}

	std::int64_t get_or_zero(const Statistic* p) noexcept {
		return p != nullptr ? std::int64_t{ *p } : std::int64_t{ 0 };
	}

	void update_pv(PVIter pv, Move move, std::optional<PVIter> childPv) noexcept {
		*pv++ = move;
		if (childPv.has_value()) {
			PVIter cpv = *childPv;
			while (cpv->not_null()) {
				*pv++ = *cpv++;
			}
		}
		pv->clear();
	}


	// History and stats update bonus, based on depth
	constexpr int stat_bonus(int d) { return std::min(154 * d - 102, 1661); }

	// History and stats update malus, based on depth
	constexpr int stat_malus(int d) { return std::min(831 * d - 269, 2666); }

	void update_continuation_histories(Search::StackIter ss, Move move, int bonus);
	void update_quiet_histories(Search::StackIter ss, Search::Worker& workerThread, Move move, int bonus);
	void update_all_stats(Search::StackIter ss,
						  Search::Worker& workerThread,
						  Move bestMove,
						  gsl::span<Move> quietsSearched,
						  Depth depth);

	// Updates stats at the end of search() when a bestMove is found
	void update_all_stats(Search::StackIter ss,
						  Search::Worker& workerThread,
						  Move bestMove,
						  gsl::span<Move> quietsSearched,
						  Depth depth)
	{
		const int bonus{ stat_bonus(depth) };
		const int malus{ stat_malus(depth) };


		update_quiet_histories(ss, workerThread, bestMove, bonus * 1216 / 1024);

		// Decrease stats for all non-best quiet moves
		for (Move move : quietsSearched) {
			update_quiet_histories(ss, workerThread, move, -malus * 1062 / 1024);
		}


		// Extra penalty for a quiet early move that was not a TT move in
		// previous ply when it gets refuted.
		if (Tracing::trace<false>(__LINE__, (ss - 1)->currentMove.not_null() && (ss - 1)->moveCount == (1 + (ss - 1)->ttHit))) {
			update_continuation_histories(ss - 1, (ss - 1)->currentMove, -malus * 966 / 1024);
		}
	}


	// Updates histories of the move pairs formed by moves
	// at ply -1, -2, -3, -4, and -6 with current move.
	void update_continuation_histories(Search::StackIter ss, Move move, int bonus) {
		static constexpr std::array<std::pair<int, int>, 6> conthist_bonuses = {
		  {{1, 1025}, {2, 621}, {3, 325}, {4, 512}, {5, 520}, {6, 534}} };

		for (const auto& [i, weight] : conthist_bonuses) {
			const Search::StackIter iter{ ss - i };
			if (Tracing::trace<false>(__LINE__, iter->currentMove.not_null())) {
				check(iter->contHist != nullptr, __FILE__, __LINE__);
				iter->contHist->lookup(move) << static_cast<std::int64_t>(bonus) * weight / 1024;
			}
		}
	}

	// Updates move sorting heuristics
	void update_quiet_histories(Search::StackIter ss, Search::Worker& workerThread, Move move, int bonus) {
		workerThread.mainHistory.lookup(move) << bonus;  // Untuned to prevent duplicate effort

		if (Tracing::trace<false>(__LINE__, std::cmp_less(ss->ply, LowPlyHistoryDepth))) {
			workerThread.lowPlyHistory.at(ss->ply).lookup(move) << static_cast<std::int64_t>(bonus) * 879 / 1024;
		}

		update_continuation_histories(ss, move, bonus * 888 / 1024);
	}
}

namespace Search {
	template <bool IsTF, NodeType NType>
	Value Worker::qsearch(const Position& pos, Search::StackIter ss, Value alpha, Value beta) {
		constexpr bool PvNode = NType != NodeType::NPV;

		check(IsTF == pos.is_tf(), __FILE__, __LINE__);
		check(-Values::Infinite <= alpha, __FILE__, __LINE__);
		check(alpha < beta, __FILE__, __LINE__);
		check(beta <= Values::Infinite, __FILE__, __LINE__);
		check(PvNode or (alpha == beta - 1), __FILE__, __LINE__);
		//check(NType != NodeType::NPV or not ss->pv.has_value(), __FILE__, __LINE__);
		check(NType != NodeType::PV or ss->pv.has_value(), __FILE__, __LINE__);

		if constexpr (PvNode) {
			if (selDepth < ss->ply + 1) {
				selDepth = ss->ply + 1;
			}
		}

		//exit if position turns out to be finished
		if (Tracing::trace<IsTF>(__LINE__, pos.is_finished())) {
			return eval_of_finished<IsTF>(pos, ss->ply);
		}

		manager->check_time(*this);

		//exit on bound pruning
		alpha = std::max(Search::mated_in(ss->ply), alpha);
		beta = std::min(Search::mate_in(ss->ply + 1), beta);
		if (Tracing::trace<IsTF>(__LINE__, alpha >= beta)) {
			check(-Values::Infinite < alpha and alpha < Values::Infinite, __FILE__, __LINE__);
			return alpha;
		}

		//static evaluation takes a lot of time, prefer tt lookup instead
		ProbeResult pr{ tt.probe(pos) };
		const bool ttHit{ pr.data.has_value() };
		ss->ttHit = ttHit;
#ifdef TT_SINGLE
		const Value ttValue{ ttHit ? Search::value_from_tt(pr.data->m_value, ss->ply) : Values::None };
		const Bound ttBound{ ttHit ? pr.data->m_bound : Bound::None };
		const bool ttValueValid{ ttValue != Values::None and (ttHit ? pr.data->m_depth : -128i8) >= QuietDepthOffset };
#endif
#ifdef TT_DUAL
		const Value ttAtLeast{ ttHit ? Search::value_from_tt(pr.data->m_atLeast, ss->ply) : Values::None };
		const Value ttAtMost{ ttHit ? Search::value_from_tt(pr.data->m_atMost, ss->ply) : Values::None };
		const bool ttAtLeastValid{ ttAtLeast != Values::None and (ttHit ? pr.data->m_depthAtLeast : -128i8) >= QuietDepthOffset };
		const bool ttAtMostValid{ ttAtMost != Values::None and (ttHit ? pr.data->m_depthAtMost : -128i8) >= QuietDepthOffset };
#endif
		const Move ttMove{ ttHit ? pr.data->m_move : Move{ Move::NoneTag{} } };

		//exit if tt value exists and is accurate enough
		if (Tracing::trace<IsTF>(__LINE__, ttHit)) {
#ifdef TT_SINGLE
			if (Tracing::trace<IsTF>(__LINE__, ttValueValid)) {
				if (Tracing::trace<IsTF>(__LINE__, (ttBound & Bound::AtLeast) == Bound::AtLeast and ttValue >= beta)) {
					check(-Values::Infinite < ttValue and ttValue < Values::Infinite, __FILE__, __LINE__);
					return ttValue;
				} else if (Tracing::trace<IsTF>(__LINE__, (ttBound & Bound::AtMost) == Bound::AtMost and ttValue <= alpha)) {
					check(-Values::Infinite < ttValue and ttValue < Values::Infinite, __FILE__, __LINE__);
					return ttValue;
				} else if constexpr (PvNode) {
					if (Tracing::trace<IsTF>(__LINE__, ttBound == Bound::Exact)) {
						check(-Values::Infinite < ttValue and ttValue < Values::Infinite, __FILE__, __LINE__);
						return ttValue;
					}
				}
			}
#endif
#ifdef TT_DUAL
			if (Tracing::trace<false>(__LINE__, ttAtMostValid and ttAtMost <= alpha)) {
				check(-Values::Infinite < ttAtMost and ttAtMost < Values::Infinite, __FILE__, __LINE__);
				return ttAtMost;
			} else if (Tracing::trace<false>(__LINE__, ttAtLeastValid and ttAtLeast >= beta)) {
				check(-Values::Infinite < ttAtLeast and ttAtLeast < Values::Infinite, __FILE__, __LINE__);
				return ttAtLeast;
			} else if constexpr (PvNode) {
				if (Tracing::trace<false>(__LINE__, ttAtLeastValid and ttAtMostValid and ttAtLeast == ttAtMost)) {
					check(-Values::Infinite < ttAtLeast and ttAtLeast < Values::Infinite, __FILE__, __LINE__);
					return ttAtLeast;
				}
			}
#endif
		}

		Value bestValue = -Values::Infinite;

		//load tt eval or do slow static evaluation
		if (Tracing::trace<IsTF>(__LINE__, ttHit)) {
			if (Tracing::trace<IsTF>(__LINE__, (ss->staticEval = bestValue = pr.data->m_eval) == Values::None)) {
				ss->staticEval = bestValue = get_static_eval<IsTF>(eval, evalAux, pos);
			}

#ifdef TT_SINGLE
			if (Tracing::trace<IsTF>(__LINE__, ttValueValid)) {
				if (Tracing::trace<IsTF>(__LINE__, (ttBound & Bound::AtLeast) == Bound::AtLeast)) {
					bestValue = std::max(bestValue, ttValue);
				}
				if (Tracing::trace<IsTF>(__LINE__, (ttBound & Bound::AtMost) == Bound::AtMost)) {
					bestValue = std::min(bestValue, ttValue);
				}
			}
#endif
#ifdef TT_DUAL
			if (Tracing::trace<false>(__LINE__, ttAtLeastValid)) {
				bestValue = std::max(bestValue, ttAtLeast);
			}
			if (Tracing::trace<false>(__LINE__, ttAtMostValid)) {
				bestValue = std::min(bestValue, ttAtMost);
			}
#endif
		} else {
			ss->staticEval = bestValue = get_static_eval<IsTF>(eval, evalAux, pos);
			pr.writer.save(pos, Values::None, false, Bound::Exact, StaticDepth, Move{ Move::NoneTag{} }, ss->staticEval, tt.generation());
		}

		//exit if bestValue is better than beta
		if (Tracing::trace<IsTF>(__LINE__, bestValue >= beta)) {
			if (Tracing::trace<IsTF>(__LINE__, not pr.data.has_value())) {
				pr.writer.save(pos, Search::value_to_tt(bestValue, ss->ply), false, Bound::AtLeast, QuietDepthOffset, Move{ Move::NoneTag{} }, ss->staticEval, tt.generation());
			}

			check(-Values::Infinite < bestValue and bestValue < Values::Infinite, __FILE__, __LINE__);
			return bestValue;
		}

		if (Tracing::trace<IsTF>(__LINE__, bestValue > alpha)) {
			alpha = bestValue;
		}

		//exit if stopflag set
		if (threads.is_stopflag_set()) {
			return bestValue;
		}

		Move bestMove{ Move::NoneTag{} };
		std::size_t moveCount{ 0 };

		const std::array<const ContinuationSubHistory*, 6> contHist{ {
				(ss - 1)->contHist, (ss - 2)->contHist,
				(ss - 3)->contHist, (ss - 4)->contHist,
				(ss - 5)->contHist, (ss - 6)->contHist
			} };
		const Move* counterMove{ counterMoveHistory.clookup((ss - 1)->currentMove) };

		MovePick::Quiet mp{ eval, pos, (ttMove.not_null() ? &ttMove : nullptr), &mainHistory, &lowPlyHistory, &contHist, counterMove, ss->ply, IsTF };

		Move move{ Move::NoneTag{} };
		while ((move = mp.next_move()).not_null()) {
			++moveCount;

			manager->check_time(*this);

			if (threads.is_stopflag_set()) {
				check(-Values::Infinite < bestValue and bestValue < Values::Infinite, __FILE__, __LINE__);
				return bestValue;
			}

			if constexpr (PvNode) {
				(ss + 1)->pv.reset();
			}

			if (Tracing::trace<IsTF>(__LINE__, not is_loss(bestValue))) {
				//move count pruning
				if (Tracing::trace<IsTF>(__LINE__, moveCount > 2)) {
					break;//conditions to get here will never change with other moves, just skip even generating them
				}

				if (Tracing::trace<IsTF>(__LINE__, get_or_zero(contHist.at(0)->clookup(move)) < 0
					and get_or_zero(contHist.at(1)->clookup(move)) < 0)) {
					continue;
				}
			}

			ss->currentMove = move;
			ss->contHist = &continuationHistory.lookup(move);
			(ss + 1)->ply = ss->ply + 1;

			nodes.fetch_add(1, std::memory_order::relaxed);
			Position child = pos.do_move(move);
			tt.prefetch(child);

			Value value{ Values::None };
			PVArr pvarr{};
			pvarr.fill(Move{ Move::NoneTag{} });

			if constexpr (PvNode) {
				(ss + 1)->pv = pvarr.begin();
			}

			value = qsearch_internal_dispatch<IsTF, NType, NType>(child, ss, alpha, beta);
			check(-Values::Infinite < value and value < Values::Infinite, __FILE__, __LINE__);

			/*
#ifdef POSITION_ALTERNATIVES
			if constexpr (IsTF) {
				value = -qsearch<false, NType>(child, ss + 1, -beta, -alpha);
			} else {
				//check tt for stored best altPos (encoded as fugMove None->Pos)
				ProbeResult altpr{ tt.probe(child) };
				const bool altTtHit{ altpr.data.has_value() };
				const std::uint8_t ttAltPos{ altTtHit ? altpr.data->m_move.fug_to1() : 255ui8 };
#ifdef TT_SINGLE
				const Value ttAltValue{ altTtHit ? Search::value_from_tt(altpr.data->m_value, ss->ply) : Values::None };
				const Bound ttAltBound{ altTtHit ? altpr.data->m_bound : Bound::None };
				const bool ttAltValueValid{ ttAltValue != Values::None and (altTtHit ? altpr.data->m_depth : -128i8) >= QuietDepthOffset };
#endif
#ifdef TT_DUAL
				const Value ttAltAtLeast{ altTtHit ? Search::value_from_tt(altpr.data->m_atLeast, ss->ply) : Values::None };
				const Value ttAltAtMost{ altTtHit ? Search::value_from_tt(altpr.data->m_atMost, ss->ply) : Values::None };
				const bool ttAltAtLeastValid{ ttAltAtLeast != Values::None and (altTtHit ? altpr.data->m_depthAtLeast : -128i8) >= QuietDepthOffset };
				const bool ttAltAtMostValid{ ttAltAtMost != Values::None and (altTtHit ? altpr.data->m_depthAtMost : -128i8) >= QuietDepthOffset };
#endif

				//do not look at alt pos if tt value exists and is accurate enough
				if (Tracing::trace<IsTF>(__LINE__, altTtHit)) {
#ifdef TT_SINGLE
					if (Tracing::trace<IsTF>(__LINE__, ttAltValueValid)) {
						if (Tracing::trace<IsTF>(__LINE__, (ttAltBound & Bound::AtMost) == Bound::AtMost and ttAltValue <= alpha)) {
							check(-Values::Infinite < ttAltValue and ttAltValue < Values::Infinite);
							value = ttAltValue;
						} else if (Tracing::trace<IsTF>(__LINE__, (ttAltBound & Bound::AtLeast) == Bound::AtLeast and ttAltValue >= beta)) {
							check(-Values::Infinite < ttAltValue and ttAltValue < Values::Infinite);
							value = ttAltValue;
						} else if constexpr (PvNode) {
							if (Tracing::trace<IsTF>(__LINE__, ttAltBound == Bound::Exact)) {
								check(-Values::Infinite < ttAltValue and ttAltValue < Values::Infinite);
								value = ttAltValue;
							}
						}
					}
#endif
#ifdef TT_DUAL
					if (Tracing::trace<__LINE__>(ttAltAtLeastValid and ttAltAtLeast >= beta)) {
						check(-Values::Infinite < ttAltAtLeast and ttAltAtLeast < Values::Infinite);
						value = ttAltAtLeast;
					} else if (Tracing::trace<__LINE__>(ttAltAtMostValid and ttAltAtMost <= alpha)) {
						check(-Values::Infinite < ttAltAtMost and ttAltAtMost < Values::Infinite);
						value = ttAltAtMost;
					} else if constexpr (PvNode) {
						if (Tracing::trace<__LINE__>(ttAltAtLeastValid and ttAltAtMostValid and ttAltAtLeast == ttAtMost)) {
							check(-Values::Infinite < ttAltAtLeast and ttAltAtLeast < Values::Infinite);
							value = ttAltAtLeast;
						}
					}
#endif
				}

				if (Tracing::trace<IsTF>(__LINE__, value == Values::None)) {
					const std::uint8_t actualPos{ child.pos<Player::F>() };
					AltPosHelper altPosHelper{ child.alt_pos() };
					const AltPosBitset actualAltPos{ child.get_alt_pos() };
					child.clear_alt_pos();

					(ss + 1)->pv = std::next(pvarr.begin());

					Value altValue{ Values::Infinite };
					Value altBeta{ beta };
					std::uint8_t bestPos{ 255ui8 };
					AltPosOrdered orderedHelper{ eval, child, 255ui8, ttAltPos, altPosHelper.begin(), altPosHelper.end() };
					for (const std::uint8_t altPos : orderedHelper) {
						manager->check_time(*this);
						if (threads.is_stopflag_set()) {
							return Values::Zero;
						}
						nodes.fetch_add(1, std::memory_order::relaxed);
						child.assume_f_pos(altPos);
						tt.prefetch(child);
						const Value subValue{ -qsearch<true, NType>(child, ss + 1, -altBeta, -alpha) };

						if (Tracing::trace<IsTF>(__LINE__, subValue < altValue)) {
							altBeta = altValue = subValue;
							bestPos = altPos;
							pvarr.front() = Move{ altPos };
							if (Tracing::trace<IsTF>(__LINE__, altValue <= alpha)) {
								break;
							}
						}
					}
					child.assume_f_pos(actualPos);
					child.set_alt_pos(actualAltPos);
					altpr.writer.save(child, Search::value_to_tt(altValue, ss->ply + 1),
									  altValue >= beta ? Bound::AtLeast : altValue > alpha ? Bound::Exact : Bound::AtMost,
									  QuietDepthOffset, Move{ bestPos, Card::None },
									  altTtHit ? altpr.data->m_eval : Values::None, tt.generation());
					value = altValue;
					(ss + 1)->pv = pvarr.begin();
					child.set_alt_pos(actualAltPos);
				} else {
					pvarr.front() = Move{ ttAltPos };
				}
			}
#endif
#ifdef POSITION_OMNISCIENT
			value = -qsearch<not IsTF, NType>(child, ss + 1, -beta, -alpha);
#endif
			*/

			if (Tracing::trace<IsTF>(__LINE__, value > bestValue)) {
				bestValue = value;

				if (Tracing::trace<IsTF>(__LINE__, value > alpha)) {
					bestMove = move;

					if constexpr (PvNode) {
						if (Tracing::trace<IsTF>(__LINE__, ss->pv.has_value())) {
							update_pv(ss->pv.value(), move, (ss + 1)->pv);
						}
					}

					if (Tracing::trace<IsTF>(__LINE__, value < beta)) {
						alpha = value;
					} else {
						break;
					}
				}
			}
		}

		check(-Values::Infinite < bestValue and bestValue < Values::Infinite, __FILE__, __LINE__);
		pr.writer.save(pos, Search::value_to_tt(bestValue, ss->ply), ttHit and pr.data->is_pv,
				 bestValue >= beta ? Bound::AtLeast : PvNode && (bestMove.not_null() || moveCount == 0) ? Bound::Exact : Bound::AtMost,
				 QuietDepthOffset, bestMove, ss->staticEval, tt.generation());
		if (Tracing::trace<IsTF>(__LINE__, bestMove.not_null() and (ss - 1)->currentMove.not_null())) {
			counterMoveHistory.lookup((ss - 1)->currentMove) = bestMove;
		}

		return bestValue;
	}

	template <bool IsTF, NodeType NType>
	Value Worker::search(const Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth, bool cutNode) {
		constexpr bool PvNode = NType != NodeType::NPV;
		constexpr bool RootNode = NType == NodeType::Root;
		const bool allNode = not (PvNode or cutNode);

		check(IsTF == pos.is_tf(), __FILE__, __LINE__);
		check(not RootNode or depth > 0, __FILE__, __LINE__);
		check(NType != NodeType::PV or ss->pv.has_value(), __FILE__, __LINE__);
		check(-Values::Infinite <= alpha, __FILE__, __LINE__);
		check(alpha < beta, __FILE__, __LINE__);
		check(beta <= Values::Infinite, __FILE__, __LINE__);
		check(PvNode or (alpha == beta - 1), __FILE__, __LINE__);
#ifdef SEARCH_AB
		//check(not (PvNode and (alpha == beta - 1)), __FILE__, __LINE__);	//for now, this could potentially actually happen
#endif
		check(not (PvNode and cutNode), __FILE__, __LINE__);

		if (Tracing::trace<IsTF>(__LINE__, depth <= 0)) {
			constexpr NodeType ContNodeType = PvNode ? NodeType::PV : NodeType::NPV;
			return qsearch<IsTF, ContNodeType>(pos, ss, alpha, beta);
		}

		check(0 < depth /*and depth < 50*/, __FILE__, __LINE__);

		/// 
		/// Step 1
		///		Initialize Node
		/// 
		
		ss->moveCount = 0;

		//check the available remaining time
		manager->check_time(*this);

		//update selDepth for the GUI
		if constexpr (PvNode) {
			if (selDepth < ss->ply + 1) {
				selDepth = ss->ply + 1;
			}
		}

		//exit if position is finished
		if (Tracing::trace<IsTF>(__LINE__, pos.is_finished())) {
			return eval_of_finished<IsTF>(pos, ss->ply);
		}

		if constexpr (not RootNode) {
			/// 
			/// Step 2
			///		check for stopped search
			/// 
			if (threads.is_stopflag_set()) {
				return get_static_eval<IsTF>(eval, evalAux, pos);
			}

			/// 
			/// Step 3
			///		mate distance pruning
			/// 
			alpha = std::max(Search::mated_in(ss->ply), alpha);
			beta = std::min(Search::mate_in(ss->ply + 1), beta);
			if (Tracing::trace<IsTF>(__LINE__, alpha >= beta)) {
				check(-Values::Infinite < alpha and alpha < Values::Infinite, __FILE__, __LINE__);
				return alpha;
			}
		}
		
		const Move prevMove{ (ss - 1)->currentMove };
		Move bestMove{ Move::NoneTag{} };
		const int priorReduction{ (ss - 1)->reduction };
		(ss - 1)->reduction = 0;
		ss->statScore = 0;
		ss->isPvNode = PvNode;
		(ss + 2)->cutoffCnt = 0;

		/// 
		/// Step 4
		///		probe TT
		/// 
		ProbeResult pr{ tt.probe(pos) };
		const bool ttHit{ pr.data.has_value() };
		ss->ttHit = ttHit;
#ifdef TT_SINGLE
		const Value ttValue{ ttHit ? Search::value_from_tt(pr.data->m_value, ss->ply) : Values::None };
		const Bound ttBound{ ttHit ? pr.data->m_bound : Bound::None };
		const bool ttValueValid{ ttValue != Values::None and (ttHit ? pr.data->m_depth : -128i8) >= static_cast<int>(depth) };
#endif
#ifdef TT_DUAL
		const Value ttAtLeast{ ttHit ? Search::value_from_tt(pr.data->m_atLeast, ss->ply) : Values::None };
		const Value ttAtMost{ ttHit ? Search::value_from_tt(pr.data->m_atMost, ss->ply) : Values::None };
		const bool ttAtLeastValid{ ttAtLeast != Values::None and (ttHit ? pr.data->m_depthAtLeast : -128i8) >= static_cast<int>(depth) };
		const bool ttAtMostValid{ ttAtMost != Values::None and (ttHit ? pr.data->m_depthAtMost : -128i8) >= static_cast<int>(depth) };
#endif
		const Move ttMove{ RootNode ? rootMoves.at(pvIdx).pv().front() : (ttHit ? pr.data->m_move : Move{Move::NoneTag{}}) };
		ss->ttPV = PvNode or (ttHit and pr.data->is_pv);

		//check early TT cutoff at non-PV nodes
#ifdef SEARCH_AB
		if constexpr (not PvNode) {
#endif
#ifdef TT_SINGLE
			if (Tracing::trace<IsTF>(__LINE__, ttValueValid
				and (((ttBound & Bound::AtLeast) == Bound::AtLeast and ttValue >= beta)
					or ((ttBound & Bound::AtMost) == Bound::AtMost and ttValue <= alpha)))) {
				if (Tracing::trace<IsTF>(__LINE__, ttMove.not_null())) {
					if (Tracing::trace<IsTF>(__LINE__, ttValue >= beta)) {
						update_quiet_histories(ss, *this, ttMove, Search::stat_bonus(depth));

						if (Tracing::trace<IsTF>(__LINE__, (ss - 1)->moveCount <= 2)) {
							update_continuation_histories(ss - 1, (ss - 1)->currentMove, -Search::stat_bonus(static_cast<int>(depth) + 1));
						}
					} else {
						const int penalty = -Search::stat_bonus(depth);
						mainHistory.lookup(ttMove) << penalty;
						update_continuation_histories(ss, ttMove, penalty);
					}
				}

				check(-Values::Infinite < ttValue and ttValue < Values::Infinite, __FILE__, __LINE__);
				return ttValue;
			}
#endif
#ifdef TT_DUAL
			if (Tracing::trace<false>(__LINE__, (ttAtLeastValid and ttAtLeast >= beta) or (ttAtMostValid and ttAtMost <= alpha))) {
				if (Tracing::trace<false>(__LINE__, ttMove.not_null())) {
					if (Tracing::trace<false>(__LINE__, ttAtLeast >= beta)) {
						update_quiet_histories(ss, *this, ttMove, Search::stat_bonus(depth));

						if (Tracing::trace<false>(__LINE__, (ss - 1)->moveCount <= 2)) {
							update_continuation_histories(ss - 1, (ss - 1)->currentMove, -Search::stat_bonus(static_cast<int>(depth) + 1));
						}
					} else {
						const int penalty = -Search::stat_bonus(depth);
						mainHistory.lookup(ttMove) << penalty;
						update_continuation_histories(ss, ttMove, penalty);
					}
				}

				if (Tracing::trace<false>(__LINE__, ttAtLeastValid and ttAtLeast >= beta)) {
					check(-Values::Infinite < ttAtLeast and ttAtLeast < Values::Infinite, __FILE__, __LINE__);
					return ttAtLeast;
				}
				check(-Values::Infinite < ttAtMost and ttAtMost < Values::Infinite, __FILE__, __LINE__);
				return ttAtMost;
			}
#endif
#ifdef SEARCH_AB
		}
#endif

		/// 
		/// Step 5
		///		static evaluation of the position
		/// 
		Value sEval{};
		if (Tracing::trace<IsTF>(__LINE__, ttHit)) {
			ss->staticEval = sEval = pr.data->m_eval;
			if (Tracing::trace<IsTF>(__LINE__, sEval == Values::None)) {
				ss->staticEval = sEval = get_static_eval<IsTF>(eval, evalAux, pos);
			}

			//TT value is used as a better position evaluation
#ifdef TT_SINGLE
			if (Tracing::trace<IsTF>(__LINE__, ttValueValid)) {
				if (Tracing::trace<IsTF>(__LINE__, (ttBound & Bound::AtLeast) == Bound::AtLeast)) {
					sEval = std::max(sEval, ttValue);
				} else if (Tracing::trace<IsTF>(__LINE__, (ttBound & Bound::AtMost) == Bound::AtMost)) {
					sEval = std::min(sEval, ttValue);
				}
			}
#endif
#ifdef TT_DUAL
			if (Tracing::trace<IsTF>(__LINE__, ttAtLeastValid)) {
				sEval = std::max(sEval, ttAtLeast);
			}
			if (Tracing::trace<IsTF>(__LINE__, ttAtMostValid)) {
				sEval = std::min(sEval, ttAtMost);
			}
#endif
		} else {
			ss->staticEval = sEval = get_static_eval<IsTF>(eval, evalAux, pos);
			pr.writer.save(pos, Values::None, ss->ttPV, Bound::Exact, StaticDepth, Move{ Move::NoneTag{} }, sEval, tt.generation());
		}

		// Use static evaluation difference to improve quiet move ordering
		if (Tracing::trace<IsTF>(__LINE__, prevMove.not_null() and
#ifdef TT_SINGLE
			ttHit and pr.data->m_depth - 2 <= depth
#endif
#ifdef TT_DUAL
			ttHit and std::max(pr.data->m_depthAtLeast, pr.data->m_depthAtMost) - 2 <= depth
#endif
			))
		{
			const int bonus{ std::clamp(-10 * int((ss - 1)->staticEval + ss->staticEval), -1858, 1492) + 661 };
			mainHistory.lookup(prevMove) << bonus * 1057 / 1024;
		}

		//set up improving flag
		bool improving{ (ss - 2)->staticEval != Values::None and ss->staticEval > (ss - 2)->staticEval };
		const bool opponentWorsening{ (ss - 1)->staticEval != Values::None and ss->staticEval > -(ss - 1)->staticEval };

		if (Tracing::trace<IsTF>(__LINE__, priorReduction >= 3 and !opponentWorsening)) {
			depth++;
		}
		if (Tracing::trace<IsTF>(__LINE__, priorReduction >= 1 and depth >= 2 and ss->staticEval + (ss - 1)->staticEval > 175)) {
			depth--;
		}

		/// 
		/// Step 6
		///		Razoring
		/// 
		if constexpr (not PvNode) {
			if (Tracing::trace<IsTF>(__LINE__, sEval < alpha - 486 - 325i64 * static_cast<int>(depth * depth))) {
				return qsearch<IsTF, NodeType::NPV>(pos, ss, alpha, beta);
			}
		}

		if (Tracing::trace<IsTF>(__LINE__, sEval < alpha - 456 - 252ll * static_cast<int>(depth * depth))) {
			const Value value{ qsearch<IsTF, NodeType::NPV>(pos, ss, alpha - 1, alpha) };
			if (Tracing::trace<IsTF>(__LINE__, value < alpha)) {
				check(-Values::Infinite < value and value < Values::Infinite, __FILE__, __LINE__);
				return value;
			}
		}

		/// 
		/// Step 7
		///		Futility pruning
		/// 
		if (Tracing::trace<IsTF>(__LINE__, not ss->ttPV
			and depth < 14
			and sEval - Search::futility_margin(depth, cutNode and not ss->ttHit, improving, opponentWorsening, (ss - 1)->statScore) >= beta
			and sEval >= beta
			and ttMove.is_null()
			and not is_loss(beta)
			and not is_win(sEval)))
		{
			const Value result{ beta + (sEval - beta) / 3 };
			check(-Values::Infinite < result and result < Values::Infinite, __FILE__, __LINE__);
			return result;
		}

		/// 
		/// Step 8
		///		Null move search
		/// 
		if constexpr (not PvNode) {
			if (Tracing::trace<IsTF>(__LINE__, cutNode
				and (ss - 1)->currentMove.not_null()
				and sEval >= beta
				and ss->staticEval >= beta - 19ll * static_cast<int>(depth) + 389
				and ss->ply >= nmpMinPly
				and not is_loss(beta)))
			{
				check(static_cast<std::int64_t>(sEval) - static_cast<std::int64_t>(beta) >= 0, __FILE__, __LINE__);

				const int R{ util::narrow<int>(std::min((static_cast<std::int64_t>(sEval) - static_cast<std::int64_t>(beta)) / 213, 6i64) + static_cast<int>(depth) / 3 + 5) };

				ss->currentMove.clear();
				ss->contHist = &continuationHistory.lookup(Move{ Move::NoneTag{} });
				(ss + 1)->pv.reset();

				Position child = pos.do_null_move();
				tt.prefetch(child);

				Value nullValue{ Values::Infinite };
#ifdef POSITION_ALTERNATIVES
				if constexpr (IsTF) {
					tt.prefetch(child);
					nullValue = -search<false, NodeType::NPV>(child, ss + 1, -beta, -beta + 1, depth - static_cast<Depth>(R), !cutNode);
				} else {
					const std::uint8_t actualPos{ child.pos<Player::F>() };
					const AltPosBitset actualAltPos{ child.get_alt_pos() };
					AltPosHelper altPosHelper{ child.alt_pos() };
					AltPosOrdered orderedHelper{ eval, child, 255, 255, altPosHelper.begin(), altPosHelper.end() };
					child.clear_alt_pos();
					for (const std::uint8_t altPos : orderedHelper) {
						manager->check_time(*this);
						if (threads.is_stopflag_set()) {
							return Values::Zero;
						}
						child.assume_f_pos(altPos);
						tt.prefetch(child);
						const Value subValue{ -search<true, NodeType::NPV>(child, ss + 1, -beta, -beta + 1, depth - static_cast<Depth>(R), !cutNode) };
						
						if (Tracing::trace<IsTF>(__LINE__, subValue < nullValue)) {
							nullValue = subValue;
							if (Tracing::trace<IsTF>(__LINE__, nullValue < beta)) {
								//next check after this is already false if this holds
								//no need to check further
								break;
							}
						}
					}
					child.assume_f_pos(actualPos);
					child.set_alt_pos(actualAltPos);
				}
#endif
#ifdef POSITION_OMNISCIENT
				nullValue = -search<not IsTF, NodeType::NPV>(child, ss + 1, -beta, -beta + 1, depth - static_cast<Depth>(R), !cutNode);
#endif

				if (Tracing::trace<IsTF>(__LINE__, nullValue >= beta and not is_win(nullValue))) {
					if (Tracing::trace<IsTF>(__LINE__, nmpMinPly or depth < 16)) {
						check(-Values::Infinite < nullValue and nullValue < Values::Infinite, __FILE__, __LINE__);
						return nullValue;
					}

					check(nmpMinPly == 0, __FILE__, __LINE__);

					nmpMinPly = ss->ply + 3 * static_cast<int>(depth - static_cast<Depth>(R)) / 4;

					const Value v = search<IsTF, NodeType::NPV>(pos, ss, beta - 1, beta, depth - static_cast<Depth>(R), false);

					nmpMinPly = 0;

					if (Tracing::trace<IsTF>(__LINE__, v >= beta)) {
						check(-Values::Infinite < v and v < Values::Infinite, __FILE__, __LINE__);
						return v;
					}
				}
			}
		}

		improving |= ss->staticEval >= beta + 94;

		/// 
		/// Step 9
		///		Internal iterative reductions
		/// 
		if (Tracing::trace<IsTF>(__LINE__, (!allNode and depth >= (PvNode ? 5 : 7)) and ttMove.is_null())) {
			depth--;
		}

		/// 
		/// Step 10
		///		ProbCut
		/// 
		//* nothing for now *//

		const std::array<const ContinuationSubHistory*, 6> contHist{ { (ss - 1)->contHist, (ss - 2)->contHist,
																	   (ss - 3)->contHist, (ss - 4)->contHist,
																	   (ss - 5)->contHist, (ss - 6)->contHist } };
		const Move* counterMove{ counterMoveHistory.clookup((ss - 1)->currentMove) };

		MovePick::Regular mp{ eval, pos, (ttMove.not_null() ? &ttMove : nullptr), &mainHistory, &lowPlyHistory, &contHist, counterMove, ss->ply, IsTF };

		Value bestValue{ -Values::Infinite };
		bool moveCountPruning{ false };
		int moveCount{ 0 };
		std::vector<Move> quietsSearched{};

		/// 
		/// Step 11
		///		Loop through moves
		/// 
		Move move{ Move::NoneTag{} };
		while ((move = mp.next_move(moveCountPruning)).not_null()) {
			check(not (RootNode and ss->pv.has_value()), __FILE__, __LINE__);

			Value value = -Values::Infinite;

			if constexpr (RootNode) {
				if (std::find(rootMoves.begin() + pvIdx, rootMoves.end(), move) == rootMoves.end()) {
					continue;
				}
			}

			ss->moveCount = ++moveCount;

			manager->check_time(*this);
			if (threads.is_stopflag_set()) {
				check(-Values::Infinite < sEval and sEval < Values::Infinite, __FILE__, __LINE__);
				return sEval;
			}

			if constexpr (RootNode) {
				if (is_mainthread() and rootDepth >= PV_Min_Depth and nodes >= PV_Min_Nodes) {
					main_manager()->updates.onIter(InfoIteration{ depth, move, moveCount + pvIdx });
				}
			}

			if constexpr (PvNode) {
				(ss + 1)->pv.reset();
			}

			int extension{ 0 };
			Depth newDepth{ depth - Depth{ 1 } };
			const std::int64_t delta{ static_cast<std::int64_t>(beta) - static_cast<std::int64_t>(alpha) };
			int r{ static_cast<int>(reduction(improving, depth, util::narrow<int>(moveCount), delta)) };

			if (Tracing::trace<IsTF>(__LINE__, ss->ttPV)) {
				r += 968;
			}

			/// 
			/// Step 12
			///		Pruning at shallow depth
			/// 

			if constexpr (not RootNode) {
				if (Tracing::trace<IsTF>(__LINE__, moveCount > 1 and not is_loss(bestValue))) {
					moveCountPruning = moveCount >= Search::futility_move_count(improving, depth);

					int lmrDepth{ static_cast<int>(newDepth) - r / 1024 };

					const std::int64_t moveContHistory{ get_or_zero(contHist.at(0)->clookup(move))
														+ get_or_zero(contHist.at(1)->clookup(move)) };

					if (Tracing::trace<IsTF>(__LINE__, moveContHistory < -4229i64 * static_cast<int>(depth))) {
						continue;
					}

					const std::int64_t moveFullHistory{ moveContHistory + 68 * get_or_zero(mainHistory.clookup(move)) / 32 };

					lmrDepth += util::narrow<int>(std::clamp<std::int64_t>(moveFullHistory / 3388, -std::numeric_limits<int>::max(), std::numeric_limits<int>::max()));

					//futility pruning
					const Value futilityValue{ ss->staticEval + (bestMove.not_null() ? 46 : 138) + 117 * lmrDepth
						+ 102 * (bestValue < ss->staticEval - 127 and ss->staticEval > alpha - 50) };

					if (Tracing::trace<IsTF>(__LINE__, lmrDepth < 12 and futilityValue <= alpha)) {
						if (Tracing::trace<IsTF>(__LINE__, bestValue <= futilityValue and not is_decisive(bestValue) and not is_win(futilityValue))) {
							bestValue = futilityValue;
						}
						continue;
					}
				}
			}

			/// 
			/// Step 13
			///		Extensions
			/// 
			
			if (Tracing::trace<IsTF>(__LINE__, ss->ply < static_cast<int>(rootDepth) * 2)) {
				//here would be singular extension search...
				if constexpr (not RootNode) {
					if (Tracing::trace<IsTF>(__LINE__, move == ttMove	//this check requires ttHit to be true, so we can access the optional tt probe result safely
						and depth >= 6 - (completedDepth > 27) + ss->ttPV
#ifdef TT_SINGLE
						and (ttBound & Bound::AtLeast) == Bound::AtLeast
						and is_valid(ttValue)
						and not is_decisive(ttValue)
						and pr.data->m_depth >= static_cast<int>(depth) - 3
#endif
#ifdef TT_DUAL
						and is_valid(ttAtLeast)
						and not is_decisive(ttAtLeast)
						and pr.data->m_depthAtLeast >= static_cast<int>(depth) - 3
#endif
						)) {
						// singular extension search...
						// currently unimplemented as a single excluded move often doesn't change much in scotland yard
						// as it has WAY TOO MANY possible (similar enough) moves to search from
						extension = 0;
						std::ignore = extension;
					}
				}
			}

			/// 
			/// Step 14
			///		do the move
			/// 

			newDepth += extension;

			ss->currentMove = move;
			ss->isTTMove = move == ttMove;
			ss->contHist = &continuationHistory.lookup(move);
			(ss + 1)->ply = ss->ply + 1;

			const std::uint64_t nodeCount{ RootNode ? nodes.load(std::memory_order::relaxed) : 0 };
			nodes.fetch_add(1, std::memory_order::relaxed);
			Position child = pos.do_move(move);
			tt.prefetch(child);

			//reduction adjustments
			if (Tracing::trace<IsTF>(__LINE__, ss->ttPV)) {
				r -= 2437
					+ PvNode * 926
#ifdef TT_SINGLE
					+ (ttValue > alpha) * 901
					+ ttValueValid * (943 + cutNode * 1180)
#endif
#ifdef TT_DUAL
					+ (ttAtLeast > alpha) * 901
					+ ttAtLeastValid * (943 + cutNode * 1180)
#endif
					;
			}

			r += 316;
			r -= moveCount * 66;

			if constexpr (PvNode) {
				if (Tracing::trace<IsTF>(__LINE__, abs(bestValue) <= 2078000)) {
					r -= risk_tolerance(bestValue);
				}
			}

			// Increase reduction for cut nodes
			if (Tracing::trace<IsTF>(__LINE__, cutNode)) {
				r += 2864 + 966 * ttMove.is_null();
			}

			// Increase reduction if next ply has a lot of fail high
			if (Tracing::trace<IsTF>(__LINE__, (ss + 1)->cutoffCnt > 2)) {
				r += 1036 + allNode * 848;
			}
			// For first picked move (ttMove) reduce reduction
			else if (Tracing::trace<IsTF>(__LINE__, ss->isTTMove)) {
				r -= 2006;
			}

			ss->statScore = 2 * get_or_zero(mainHistory.clookup(move))
				+ get_or_zero(contHist.at(0)->clookup(move))
				+ get_or_zero(contHist.at(1)->clookup(move)) - 3206;

			// Decrease/increase reduction for moves with a good/bad history
			r -= util::narrow<int>(std::clamp<std::int64_t>(ss->statScore * 826 / 8192, -std::numeric_limits<int>::max() / 4, std::numeric_limits<int>::max() / 4));

			/// 
			/// Step 15
			///		late move reduction
			/// 

			if (Tracing::trace<IsTF>(__LINE__, depth >= 2 and moveCount > 1)) {
				const Depth d{ std::max(1, std::min(static_cast<int>(newDepth) - r / 1024,
								   static_cast<int>(newDepth) + not allNode + (PvNode and bestMove.is_null())))
					+ (not cutNode and (ss - 1)->isPvNode and moveCount < 8) };

				ss->reduction = newDepth - d;
				value = search_internal_dispatch<IsTF, NType, NodeType::NPV>(child, ss, alpha, alpha + 1, d, true);
				ss->reduction = 0;

				if (Tracing::trace<IsTF>(__LINE__, value > alpha and d < newDepth)) {
					const bool doDeeperSearch = value > (bestValue + 42 + 2i64 * static_cast<int>(newDepth));
					const bool doShallowerSearch = value < bestValue + 9;

					newDepth += doDeeperSearch - doShallowerSearch;

					if (Tracing::trace<IsTF>(__LINE__, newDepth > d)) {
						value = search_internal_dispatch<IsTF, NType, NodeType::NPV>(child, ss, alpha, alpha + 1, newDepth, not cutNode);
					}

					update_continuation_histories(ss, move, 1508);
				} else if (Tracing::trace<IsTF>(__LINE__, value > alpha and value < bestValue + 9)) {
					newDepth--;
					if (Tracing::trace<IsTF>(__LINE__, value < bestValue + 4)) {
						newDepth--;
					}
				}
			}

			/// 
			/// Step 16
			///		full depth search if lmr is skipped
			/// 
			else if (Tracing::trace<IsTF>(__LINE__, not PvNode or moveCount > 1)) {
				if (Tracing::trace<IsTF>(__LINE__, ttMove.is_null())) {
					r += 1128;
				}

				if (Tracing::trace<IsTF>(__LINE__, cutNode)) {
					r += 520;
				}

				value = search_internal_dispatch<IsTF, NType, NodeType::NPV>(child, ss, alpha, alpha + 1, static_cast<int>(newDepth) - (r > 3564) - (r > 4969 and newDepth > 2), not cutNode);
			}

			//PvNode only: do a full PV search on the first move or after a fail high
			PVArr pvarr{};
			pvarr.fill(Move{ Move::NoneTag{} });
			if constexpr (PvNode) {
				if (Tracing::trace<IsTF>(__LINE__, moveCount == 1 or value > alpha)) {
					(ss + 1)->pv = pvarr.begin();

					if (Tracing::trace<IsTF>(__LINE__, ss->isTTMove and rootDepth > 8)) {
						newDepth = std::max(static_cast<int>(newDepth), 1);
					}

					value = search_internal_dispatch<IsTF, NType, NodeType::PV>(child, ss, alpha, beta, newDepth, false);
				}
			}

			check(-Values::Infinite < value and value < Values::Infinite, __FILE__, __LINE__);

			/// 
			/// Step 17
			///		check for a new best move
			/// 
			if (threads.is_stopflag_set()) {
				check(-Values::Infinite < sEval and sEval < Values::Infinite, __FILE__, __LINE__);
				return sEval;
			}

			if constexpr (RootNode) {
				RootMove& rm = *std::find(rootMoves.begin(), rootMoves.end(), move);

				rm.update_stats(nodes - nodeCount, value);

				if (moveCount == 1 || value > alpha) {
					check((ss + 1)->pv.has_value(), __FILE__, __LINE__);
					rm.update(value, selDepth, (ss + 1)->pv.value());
				} else {
					rm.set_value(-Values::Infinite);
				}

				// PV move or new best move?
				if (moveCount == 1 || value > alpha) {
					rm.m_value = rm.m_syiValue = value;
					rm.set_selDepth(selDepth);
					rm.scoreLowerbound = rm.scoreUpperbound = false;

					if (value >= beta) {
						rm.scoreLowerbound = true;
						rm.m_syiValue = beta;
					} else if (value <= alpha) {
						rm.scoreUpperbound = true;
						rm.m_syiValue = alpha;
					}

					/*check((ss + 1)->pv.has_value());
					rm.write_pv((ss + 1)->pv.value());*/

					// We record how often the best move has been changed in each iteration.
					// This information is used for time management. In MultiPV mode,
					// we must take care to only do this for the first PV line.
					if (moveCount > 1 and not pvIdx)
						++bestMoveChanges;
				} else
					// All other moves but the PV, are set to the lowest value: this
					// is not a problem when sorting because the sort is stable and the
					// move position in the list is preserved - just the PV is pushed up.
					rm.m_value = -Values::Infinite;
			}

			if (Tracing::trace<IsTF>(__LINE__, value > bestValue)) {
				bestValue = value;

				if (Tracing::trace<IsTF>(__LINE__, value > alpha)) {
					bestMove = move;

					if constexpr (PvNode and not RootNode) {
						if (Tracing::trace<IsTF>(__LINE__, ss->pv.has_value())) {
							update_pv(ss->pv.value(), move, (ss + 1)->pv);
						}
					}

					if (Tracing::trace<IsTF>(__LINE__, value >= beta)) {
						ss->cutoffCnt += (extension < 2) or PvNode;
						break;
					} else {
						// Reduce other moves if we have found at least one score improvement(~2 Elo)
						if (Tracing::trace<IsTF>(__LINE__, moveCount > 1 and depth > 2 and depth < 16 and not is_decisive(value))) {
							depth -= 2;
						}
						check(depth > 0, __FILE__, __LINE__);

						alpha = value;  // Update alpha! Always alpha < beta
					}
				}
			}

			if (Tracing::trace<IsTF>(__LINE__, move != bestMove)) {
				quietsSearched.push_back(move);
			}
		}

		/// 
		/// Step 18
		///		update stats and tt after search
		/// 

		check(moveCount != 0, __FILE__, __LINE__);
		check(-Values::Infinite < bestValue and bestValue < Values::Infinite, __FILE__, __LINE__);

		if (Tracing::trace<IsTF>(__LINE__, bestValue >= beta
			and is_valid(bestValue)
			and not is_decisive(bestValue)
			and is_valid(beta)
			and not is_decisive(beta)
			and is_valid(alpha)
			and not is_decisive(alpha)))
		{
			bestValue = (static_cast<std::int64_t>(bestValue) * static_cast<std::int64_t>(depth) + static_cast<std::int64_t>(beta)) / (static_cast<std::int64_t>(depth) + 1);
		}

		if (Tracing::trace<IsTF>(__LINE__, bestMove.not_null())) {
			update_all_stats(ss, *this, bestMove, quietsSearched, depth);

			if (Tracing::trace<IsTF>(__LINE__, (ss - 1)->currentMove.not_null())) {
				counterMoveHistory.lookup((ss - 1)->currentMove) = bestMove;
			}

			if constexpr (not PvNode) {
				const int bonus{ ss->isTTMove ? 800 : -879 };//on NPV nodes any result > alpha will produce a cutoff and will therefor be the last move searched
				update_quiet_histories(ss, *this, bestMove, bonus);
			}
		}

		//bonus for prior move that caused a fail low
		else if (Tracing::trace<IsTF>(__LINE__, (ss - 1)->currentMove.not_null())) {
			std::int64_t bonusScale = std::min(-(ss - 1)->statScore / 113, 293i64);
			bonusScale += std::min(73 * static_cast<int>(depth) - 347, 184);
			bonusScale += 33i64 * !allNode;
			bonusScale += 174i64 * ((ss - 1)->moveCount > 8);
			bonusScale += 86i64 * (ss - 1)->isTTMove;
			bonusScale += 90i64 * (ss->cutoffCnt <= 3);
			bonusScale += 144i64 * (bestValue <= ss->staticEval - 104);
			bonusScale += 128i64 * (bestValue <= -(ss - 1)->staticEval - 82);

			bonusScale = std::max(bonusScale, 0i64);

			const std::int64_t scaledBonus{ std::min(159i64 * static_cast<int>(depth) - 94, 1501i64) * bonusScale };

			update_continuation_histories(ss - 1, (ss - 1)->currentMove, util::narrow<int>(scaledBonus * 412 / 32768));

			mainHistory.lookup((ss - 1)->currentMove) << scaledBonus * 203 / 32768;
		}

		if (Tracing::trace<IsTF>(__LINE__, bestValue <= alpha)) {
			ss->ttPV = ss->ttPV or (ss - 1)->ttPV;
		}

#pragma warning(suppress: 4127) //conditional expression is constant -> would lead to code duplication if followed
		if (!(RootNode && pvIdx)) {
			pr.writer.save(pos, Search::value_to_tt(bestValue, ss->ply), ss->ttPV,
					 bestValue >= beta ? Bound::AtLeast : PvNode && bestMove.not_null() ? Bound::Exact : Bound::AtMost,
					 depth, bestMove, ss->staticEval, tt.generation());
			if (Tracing::trace<IsTF>(__LINE__, bestMove.not_null() and (ss - 1)->currentMove.not_null())) {
				counterMoveHistory.lookup((ss - 1)->currentMove) = bestMove;
			}
		}

		return bestValue;
	}

#ifdef SEARCH_AB
	template <NodeType nodeType>
	Value Worker::search_root(const Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth) {
		return pos.is_tf() ?
			search<true, nodeType>(pos, ss, alpha, beta, depth, false) :
			search<false, nodeType>(pos, ss, alpha, beta, depth, false);
	}
#endif
#ifdef SEARCH_BNS
	template <NodeType nodeType>
	Value Worker::search_root(const Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth) {
		const Value oldAlpha{ alpha };
		const Value oldBeta{ beta };
		Value test{ std::clamp(rootMoves.at(pvIdx).value(), std::min(alpha + 1, beta - 1), std::max(alpha + 1, beta - 1)) };
		while (alpha < test and test < beta) {
			std::size_t failedHighMoves{ 0 };
			for (std::size_t idx{ pvIdx }; idx != pvLast; ++idx) {
				RootMove& rm{ rootMoves.at(idx) };
				/*if (rm.value() >= test) {
					failedHighMoves += 1;
					continue;
				}*/


				ss->currentMove = rm.pv().front();
				ss->contHist = &continuationHistory.lookup(rm.pv().front());
				(ss + 1)->ply = ss->ply + 1;

				const Depth newDepth = depth - Depth{ 1 };
				const std::uint64_t nodeCount{ nodes.load(std::memory_order::relaxed) };
				nodes.fetch_add(1, std::memory_order::relaxed);
				Position child = pos.do_move(rm.pv().front());
				tt.prefetch(child);

				PVArr pvarr{};
				pvarr.fill(Move{ Move::NoneTag{} });
				(ss + 1)->pv = pvarr.begin();

				const Value value{ pos.is_tf() ?
					search_internal_dispatch<true, NodeType::Root, NodeType::PV>(child, ss, test - 1, test, newDepth, false) :
					search_internal_dispatch<false, NodeType::Root, NodeType::PV>(child, ss, test - 1, test, newDepth, false) };
//
//#ifdef POSITION_ALTERNATIVES
//				if (pos.is_tf()) {
//					value = -search<false, NodeType::PV>(child, ss + 1, -test, -(test - 1), newDepth, false);
//					check(-Values::Infinite < value and value < Values::Infinite, __FILE__, __LINE__);
//				} else {
//					//check tt for stored best altPos (encoded as fugMove None->Pos)
//					ProbeResult altpr{ tt.probe(child) };
//					const bool ttHit{ altpr.data.has_value() };
//					const std::uint8_t ttAltPos{ ttHit ? altpr.data->m_move.fug_to1() : 255ui8 };
//#ifdef TT_SINGLE
//					const Value ttAltValue{ ttHit ? Search::value_from_tt(altpr.data->m_value, ss->ply) : Values::None };
//					const Bound ttAltBound{ ttHit ? altpr.data->m_bound : Bound::None };
//					const bool ttAltValueValid{ ttAltValue != Values::None and (ttHit ? altpr.data->m_depth : -128i8) >= static_cast<int>(depth) + QuietDepthOffset };
//#endif
//#ifdef TT_DUAL
//					const Value ttAltAtLeast{ ttHit ? Search::value_from_tt(altpr.data->m_atLeast, ss->ply) : Values::None };
//					const Value ttAltAtMost{ ttHit ? Search::value_from_tt(altpr.data->m_atMost, ss->ply) : Values::None };
//					const bool ttAltAtLeastValid{ ttAltAtLeast != Values::None and (ttHit ? altpr.data->m_depthAtLeast : -128i8) >= static_cast<int>(depth) + QuietDepthOffset };
//					const bool ttAltAtMostValid{ ttAltAtMost != Values::None and (ttHit ? altpr.data->m_depthAtMost : -128i8) >= static_cast<int>(depth) + QuietDepthOffset };
//#endif
//
//					Value altValue{ Values::Infinite };
//					Tracing::trace<false>(__LINE__, ttHit);
//					//do not look at alt pos if tt value exists and is accurate enough
//					if (ttHit) {
//#ifdef TT_SINGLE
//						Tracing::trace<false>(__LINE__, ttAltValueValid and (ttAltBound & Bound::AtLeast) == Bound::AtLeast and ttAltValue >= beta);
//						if (ttAltValueValid and (ttAltBound & Bound::AtLeast) == Bound::AtLeast and ttAltValue >= beta) {
//							check(-Values::Infinite < ttAltValue and ttAltValue < Values::Infinite);
//							altValue = ttAltValue;
//						}
//						Tracing::trace<false>(__LINE__, ttAltValueValid and (ttAltBound & Bound::AtMost) == Bound::AtMost and ttAltValue <= alpha);
//						if (ttAltValueValid and (ttAltBound & Bound::AtMost) == Bound::AtMost and ttAltValue <= alpha) {
//							check(-Values::Infinite < ttAltValue and ttAltValue < Values::Infinite);
//							altValue = ttAltValue;
//						}
//#endif
//#ifdef TT_DUAL
//						Tracing::trace<false>(__LINE__, ttAltAtLeastValid and ttAltAtLeast >= beta);
//						if (ttAltAtLeastValid and ttAltAtLeast >= beta) {
//							check(-Values::Infinite < ttAltAtLeast and ttAltAtLeast < Values::Infinite, __FILE__, __LINE__);
//							altValue = ttAltAtLeast;
//						}
//						Tracing::trace<false>(__LINE__, ttAltAtMostValid and ttAltAtMost <= alpha);
//						if (ttAltAtMostValid and ttAltAtMost <= alpha) {
//							check(-Values::Infinite < ttAltAtMost and ttAltAtMost < Values::Infinite, __FILE__, __LINE__);
//							altValue = ttAltAtMost;
//						}
//#endif
//					}
//
//					Tracing::trace<false>(__LINE__, altValue == Values::Infinite);
//					if (altValue == Values::Infinite) {
//						const std::uint8_t actualPos{ child.pos<Player::F>() };
//						AltPosHelper altPosHelper{ child.alt_pos() };
//						const AltPosBitset actualAltPos{ child.get_alt_pos() };
//						child.clear_alt_pos();
//
//						(ss + 1)->pv = std::next(pvarr.begin());
//
//						Value altBeta{ -test };
//						std::uint8_t bestPos{ 255ui8 };
//						AltPosOrdered orderedHelper{ eval, child, 255ui8, ttAltPos, altPosHelper.begin(), altPosHelper.end() };
//						for (const std::uint8_t altPos : orderedHelper) {
//							manager->check_time(*this);
//							if (threads.is_stopflag_set()) {
//								return Values::Zero;
//							}
//							nodes.fetch_add(1, std::memory_order::relaxed);
//							child.assume_f_pos(altPos);
//							tt.prefetch(child);
//							const Value subValue{ -search<true, NodeType::PV>(child, ss + 1, altBeta, -(test - 1), newDepth, false) };
//							if (Tracing::trace<false>(__LINE__, subValue < altValue)) {
//								altValue = subValue;
//								if (Tracing::trace<false>(__LINE__, subValue < altBeta)) {
//									altBeta = subValue;
//								}
//								bestPos = altPos;
//								pvarr.front() = Move{ altPos };
//								if (Tracing::trace<false>(__LINE__, altValue < test)) {
//									break;
//								}
//							}
//						}
//						child.assume_f_pos(actualPos);
//						child.set_alt_pos(actualAltPos);
//						altpr.writer.save(child, Search::value_to_tt(altValue, ss->ply + 1), ss->ttPV,
//										  altValue >= beta ? Bound::AtLeast : altValue > alpha ? Bound::Exact : Bound::AtMost,
//										  static_cast<int>(newDepth) + QuietDepthOffset, Move{ bestPos, Card::None },
//										  ttHit ? altpr.data->m_eval : Values::None, tt.generation());
//						(ss + 1)->pv = pvarr.begin();
//					} else {
//						pvarr.front() = Move{ ttAltPos };
//					}
//					check(-Values::Infinite < altValue and altValue < Values::Infinite, __FILE__, __LINE__);
//					value = altValue;
//				}
//#endif
//#ifdef POSITION_OMNISCIENT
//				value = -search<not IsTF, NodeType::PV>(child, ss + 1, -test, -(test - 1), newDepth, false);
//				check(-Values::Infinite < value and value < Values::Infinite);
//#endif

				rm.update_stats(nodes.load(std::memory_order::relaxed) - nodeCount, value);

				check((ss + 1)->pv.has_value(), __FILE__, __LINE__);
				rm.update(value, selDepth, (ss + 1)->pv.value());

				rm.m_value = rm.m_syiValue = value;
				rm.set_selDepth(selDepth);
				rm.scoreLowerbound = rm.scoreUpperbound = false;

				if (Tracing::trace<false>(__LINE__, value >= oldBeta)) {
					rm.scoreLowerbound = true;
					rm.m_syiValue = oldBeta;
				} else if (Tracing::trace<false>(__LINE__, value <= oldAlpha)) {
					rm.scoreUpperbound = true;
					rm.m_syiValue = oldAlpha;
				}

				/*check((ss + 1)->pv.has_value());
				rm.write_pv((ss + 1)->pv.value());*/

				if (Tracing::trace<false>(__LINE__, value >= test)) {
					failedHighMoves += 1;
				}
			}

			if (threads.is_stopflag_set()) {
				break;
			}

			if (Tracing::trace<false>(__LINE__, failedHighMoves == 0)) {
				//all worse, reduce test value
				beta = test;
				test = alpha / 2 + beta / 2;
			} else if (Tracing::trace<false>(__LINE__, failedHighMoves == 1)) {
				break;
			} else {
				//some are better, jump up depending on the amount of failed high subtrees
				alpha = test;
				/*const double r{ (failedHighMoves - 1.0) / lastFailedHighMoves };
				lastFailedHighMoves = failedHighMoves;
				const std::int64_t delta{ (static_cast<std::int64_t>(beta) - static_cast<std::int64_t>(test)) / 2 };
				test += std::max<std::int64_t>(static_cast<std::int64_t>(r * delta), 1);*/
				test = alpha / 2 + beta / 2;
			}
		}

		return test;
	}
#endif

	template <bool IsTF, NodeType currentNodeType, NodeType nextNodeType>
	Value Worker::search_internal_dispatch(Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth, bool cutNode) {
#ifdef POSITION_ALTERNATIVES
		if constexpr (IsTF) {
			return -search<false, nextNodeType>(pos, ss + 1, -beta, -alpha, depth, cutNode);
		} else {
			ProbeResult altpr{ tt.probe(pos) };
			const bool altTtHit{ altpr.data.has_value() };
			const std::uint8_t ttAltPos{ altTtHit ? altpr.data->m_move.fug_to1() : 255ui8 };
#ifdef TT_SINGLE
			const Value ttAltValue{ altTtHit ? Search::value_from_tt(altpr.data->m_value, ss->ply) : Values::None };
			const Bound ttAltBound{ altTtHit ? altpr.data->m_bound : Bound::None };
			const bool ttAltValueValid{ ttAltValue != Values::None and (altTtHit ? altpr.data->m_depth : -128i8) >= static_cast<int>(depth) };
#endif
#ifdef TT_DUAL
			const Value ttAltAtLeast{ altTtHit ? Search::value_from_tt(altpr.data->m_atLeast, ss->ply) : Values::None };
			const Value ttAltAtMost{ altTtHit ? Search::value_from_tt(altpr.data->m_atMost, ss->ply) : Values::None };
			const bool ttAltAtLeastValid{ ttAltAtLeast != Values::None and (altTtHit ? altpr.data->m_depthAtLeast : -128i8) >= static_cast<int>(depth) };
			const bool ttAltAtMostValid{ ttAltAtMost != Values::None and (altTtHit ? altpr.data->m_depthAtMost : -128i8) >= static_cast<int>(depth) };
#endif

			Value altValue{ Values::Infinite };
			if (Tracing::trace<IsTF>(__LINE__, altTtHit)) {
#ifdef TT_SINGLE
				if (Tracing::trace<IsTF>(__LINE__, ttAltValueValid and (ttAltBound & Bound::AtLeast) == Bound::AtLeast and ttAltValue >= beta)) {
					check(-Values::Infinite < ttAltValue and ttAltValue < Values::Infinite, __FILE__, __LINE__);
					altValue = ttAltValue;
				}
				if (Tracing::trace<IsTF>(__LINE__, ttAltValueValid and (ttAltBound & Bound::AtMost) == Bound::AtMost and ttAltValue <= alpha)) {
					check(-Values::Infinite < ttAltValue and ttAltValue < Values::Infinite, __FILE__, __LINE__);
					altValue = ttAltValue;
				}
				if (Tracing::trace<IsTF>(__LINE__, ttAltValueValid and ttAltBound == Bound::Exact)) {
					check(-Values::Infinite < ttAltValue and ttAltValue < Values::Infinite, __FILE__, __LINE__);
					altValue = ttAltValue;
				}
#endif
#ifdef TT_DUAL
				if (Tracing::trace<false>(__LINE__, ttAltAtLeastValid and ttAltAtLeast >= beta)) {
					check(-Values::Infinite < ttAltAtLeast and ttAltAtLeast < Values::Infinite, __FILE__, __LINE__);
					altValue = ttAltAtLeast;
				}
				if (Tracing::trace<false>(__LINE__, ttAltAtMostValid and ttAltAtMost <= alpha)) {
					check(-Values::Infinite < ttAltAtMost and ttAltAtMost < Values::Infinite, __FILE__, __LINE__);
					altValue = ttAltAtMost;
				}
				if (Tracing::trace<false>(__LINE__, ttAltAtLeastValid and ttAltAtMostValid and ttAltAtLeast == ttAltAtMost)) {
					check(-Values::Infinite < ttAltAtLeast and ttAltAtLeast < Values::Infinite, __FILE__, __LINE__);
					altValue = ttAltAtLeast;
				}
#endif
			}

			std::optional<PVIter> dstPV{ (ss + 1)->pv };
			(ss + 1)->pv.reset();

			if (Tracing::trace<IsTF>(__LINE__, altValue == Values::Infinite)) {
				const std::uint8_t actualPos{ pos.pos<Player::F>() };
				AltPosHelper altPosHelper{ pos.alt_pos() };
				const AltPosBitset actualAltPos{ pos.get_alt_pos() };
				pos.clear_alt_pos();

				PVArr pvarr{};
				pvarr.fill(Move{ Move::NoneTag{} });
				if constexpr (nextNodeType != NodeType::NPV) {
					(ss + 1)->pv = pvarr.begin();
				} else {
					(ss + 1)->pv.reset();
				}

#ifdef ALT_MIN
				Value altBeta{ beta };
				std::uint8_t bestPos{ 255ui8 };
				AltPosOrdered orderedHelper{ eval, pos, 255ui8, ttAltPos, altPosHelper.begin(), altPosHelper.end() };
				for (const std::uint8_t altPos : orderedHelper) {
					manager->check_time(*this);
					if (threads.is_stopflag_set()) {
						return Values::Zero;
					}
					nodes.fetch_add(1, std::memory_order::relaxed);
					pos.assume_f_pos(altPos);
					tt.prefetch(pos);

					const Value subValue{ -search<true, nextNodeType>(pos, ss + 1, -altBeta, -alpha, depth, cutNode) };

					if (Tracing::trace<IsTF>(__LINE__, subValue < altValue)) {
						altValue = subValue;

						if (Tracing::trace<IsTF>(__LINE__, subValue < altBeta)) {
							altBeta = subValue;
							bestPos = altPos;

							if constexpr (currentNodeType != NodeType::NPV) {
								if (Tracing::trace<IsTF>(__LINE__, dstPV.has_value())) {
									update_pv(dstPV.value(), Move{ altPos }, (ss + 1)->pv);
								}
							}

							if (Tracing::trace<IsTF>(__LINE__, subValue <= alpha)) {
								break;
							}
						}
					}
				}
				pos.assume_f_pos(actualPos);
				pos.set_alt_pos(actualAltPos);
#endif
#ifdef ALT_AVG
				std::uint8_t bestPos{ 255ui8 };
				Value bestValue{ Values::Infinite };
				double acc{ 0 };
				std::uint64_t cnt{ 0 };
				AltPosOrdered orderedHelper{ eval, pos, 255ui8, ttAltPos, altPosHelper.begin(), altPosHelper.end() };
				for (const std::uint8_t altPos : orderedHelper) {
					manager->check_time(*this);
					if (threads.is_stopflag_set()) {
						return Values::Zero;
					}
					nodes.fetch_add(1, std::memory_order::relaxed);
					pos.assume_f_pos(altPos);
					tt.prefetch(pos);

					const Value subValue{ -search<true, nextNodeType>(pos, ss + 1, -beta, -alpha, depth, cutNode) };

					acc += static_cast<std::int64_t>(subValue);
					++cnt;

					if (Tracing::trace<IsTF>(__LINE__, subValue < bestValue)) {
						bestValue = subValue;
						bestPos = altPos;

						if (Tracing::trace<IsTF>(__LINE__, subValue < beta)) {
							bestPos = altPos;

							if constexpr (currentNodeType != NodeType::NPV) {
								if (Tracing::trace<IsTF>(__LINE__, dstPV.has_value())) {
									update_pv(dstPV.value(), Move{ altPos }, (ss + 1)->pv);
								}
							}
						}
					}
				}
				altValue = std::clamp(static_cast<std::int64_t>(acc / cnt), static_cast<std::int64_t>(-Values::Win) + ss->ply + 1, static_cast<std::int64_t>(Values::Win) - ss->ply - 1);
				pos.assume_f_pos(actualPos);
				pos.set_alt_pos(actualAltPos);
#endif
				altpr.writer.save(pos, Search::value_to_tt(altValue, ss->ply), ss->ttPV,
								  altValue >= beta ? Bound::AtLeast : altValue > alpha ? Bound::Exact : Bound::AtMost,
								  static_cast<int>(depth), Move{ bestPos, Card::None },
								  altTtHit ? altpr.data->m_eval : Values::None, tt.generation());
			} else {
				if constexpr (currentNodeType != NodeType::NPV) {
					if (Tracing::trace<IsTF>(__LINE__, dstPV.has_value())) {
						update_pv(dstPV.value(), Move{ ttAltPos }, std::nullopt);
					}
				}
			}

			(ss + 1)->pv = dstPV;

			return altValue;
		}
#endif
#ifdef POSITION_OMNISCIENT
		return -search<not IsTF, nextNodeType>(pos, ss + 1, -beta, -alpha, depth, cutNode);
#endif
	}

	template <bool IsTF, NodeType currentNodeType, NodeType nextNodeType>
	Value Worker::qsearch_internal_dispatch(Position& pos, Search::StackIter ss, Value alpha, Value beta) {
#ifdef POSITION_ALTERNATIVES
		if constexpr (IsTF) {
			return -qsearch<false, nextNodeType>(pos, ss + 1, -beta, -alpha);
		} else {
			//check tt for stored best altPos (encoded as fugMove None->Pos)
			ProbeResult altpr{ tt.probe(pos) };
			const bool altTtHit{ altpr.data.has_value() };
			const std::uint8_t ttAltPos{ altTtHit ? altpr.data->m_move.fug_to1() : 255ui8 };
#ifdef TT_SINGLE
			const Value ttAltValue{ altTtHit ? Search::value_from_tt(altpr.data->m_value, ss->ply) : Values::None };
			const Bound ttAltBound{ altTtHit ? altpr.data->m_bound : Bound::None };
			const bool ttAltValueValid{ ttAltValue != Values::None and (altTtHit ? altpr.data->m_depth : -128i8) >= QuietDepthOffset };
#endif
#ifdef TT_DUAL
			const Value ttAltAtLeast{ altTtHit ? Search::value_from_tt(altpr.data->m_atLeast, ss->ply) : Values::None };
			const Value ttAltAtMost{ altTtHit ? Search::value_from_tt(altpr.data->m_atMost, ss->ply) : Values::None };
			const bool ttAltAtLeastValid{ ttAltAtLeast != Values::None and (altTtHit ? altpr.data->m_depthAtLeast : -128i8) >= QuietDepthOffset };
			const bool ttAltAtMostValid{ ttAltAtMost != Values::None and (altTtHit ? altpr.data->m_depthAtMost : -128i8) >= QuietDepthOffset };
#endif

			Value altValue{ Values::Infinite };
			//do not look at alt pos if tt value exists and is accurate enough
			if (Tracing::trace<IsTF>(__LINE__, altTtHit)) {
#ifdef TT_SINGLE
				if (Tracing::trace<IsTF>(__LINE__, ttAltValueValid)) {
					if (Tracing::trace<IsTF>(__LINE__, (ttAltBound & Bound::AtMost) == Bound::AtMost and ttAltValue <= alpha)) {
						check(-Values::Infinite < ttAltValue and ttAltValue < Values::Infinite, __FILE__, __LINE__);
						altValue = ttAltValue;
					} else if (Tracing::trace<IsTF>(__LINE__, (ttAltBound & Bound::AtLeast) == Bound::AtLeast and ttAltValue >= beta)) {
						check(-Values::Infinite < ttAltValue and ttAltValue < Values::Infinite, __FILE__, __LINE__);
						altValue = ttAltValue;
					} else if constexpr (currentNodeType != NodeType::NPV) {
						if (Tracing::trace<IsTF>(__LINE__, ttAltBound == Bound::Exact)) {
							check(-Values::Infinite < ttAltValue and ttAltValue < Values::Infinite, __FILE__, __LINE__);
							altValue = ttAltValue;
						}
					}
				}
#endif
#ifdef TT_DUAL
				if (Tracing::trace<false>(__LINE__, ttAltAtLeastValid and ttAltAtLeast >= beta)) {
					check(-Values::Infinite < ttAltAtLeast and ttAltAtLeast < Values::Infinite, __FILE__, __LINE__);
					altValue = ttAltAtLeast;
				} else if (Tracing::trace<false>(__LINE__, ttAltAtMostValid and ttAltAtMost <= alpha)) {
					check(-Values::Infinite < ttAltAtMost and ttAltAtMost < Values::Infinite, __FILE__, __LINE__);
					altValue = ttAltAtMost;
				} else if constexpr (currentNodeType != NodeType::NPV) {
					if (Tracing::trace<false>(__LINE__, ttAltAtLeastValid and ttAltAtMostValid and ttAltAtLeast == ttAltAtMost)) {
						check(-Values::Infinite < ttAltAtLeast and ttAltAtLeast < Values::Infinite, __FILE__, __LINE__);
						altValue = ttAltAtLeast;
					}
				}
#endif
			}

			std::optional<PVIter> dstPV{ (ss + 1)->pv };
			(ss + 1)->pv.reset();

			if (Tracing::trace<IsTF>(__LINE__, altValue == Values::Infinite)) {
				const std::uint8_t actualPos{ pos.pos<Player::F>() };
				AltPosHelper altPosHelper{ pos.alt_pos() };
				const AltPosBitset actualAltPos{ pos.get_alt_pos() };
				pos.clear_alt_pos();

				PVArr pvarr{};
				pvarr.fill(Move{ Move::NoneTag{} });
				if constexpr (nextNodeType != NodeType::NPV) {
					(ss + 1)->pv = pvarr.begin();
				} else {
					(ss + 1)->pv.reset();
				}

#ifdef ALT_MIN
				Value altBeta{ beta };
				std::uint8_t bestPos{ 255ui8 };
				AltPosOrdered orderedHelper{ eval, pos, 255ui8, ttAltPos, altPosHelper.begin(), altPosHelper.end() };
				for (const std::uint8_t altPos : orderedHelper) {
					manager->check_time(*this);
					if (threads.is_stopflag_set()) {
						return Values::Zero;
					}
					nodes.fetch_add(1, std::memory_order::relaxed);
					pos.assume_f_pos(altPos);
					tt.prefetch(pos);

					const Value subValue{ -qsearch<true, nextNodeType>(pos, ss + 1, -altBeta, -alpha) };

					if (Tracing::trace<IsTF>(__LINE__, subValue < altValue)) {
						altValue = subValue;

						if (Tracing::trace<IsTF>(__LINE__, subValue < altBeta)) {
							altBeta = subValue;
							bestPos = altPos;

							if constexpr (currentNodeType != NodeType::NPV) {
								if (Tracing::trace<IsTF>(__LINE__, dstPV.has_value())) {
									update_pv(dstPV.value(), Move{ altPos }, (ss + 1)->pv);
								}
							}

							if (Tracing::trace<IsTF>(__LINE__, subValue <= alpha)) {
								break;
							}
						}
					}
				}
				pos.assume_f_pos(actualPos);
				pos.set_alt_pos(actualAltPos);
#endif
#ifdef ALT_AVG
				std::uint8_t bestPos{ 255ui8 };
				Value bestValue{ Values::Infinite };
				double acc{ 0 };
				std::uint64_t cnt{ 0 };
				AltPosOrdered orderedHelper{ eval, pos, 255ui8, ttAltPos, altPosHelper.begin(), altPosHelper.end() };
				for (const std::uint8_t altPos : orderedHelper) {
					manager->check_time(*this);
					if (threads.is_stopflag_set()) {
						return Values::Zero;
					}
					nodes.fetch_add(1, std::memory_order::relaxed);
					pos.assume_f_pos(altPos);
					tt.prefetch(pos);

					const Value subValue{ -qsearch<true, nextNodeType>(pos, ss + 1, -beta, -alpha) };

					acc += static_cast<std::int64_t>(subValue);
					++cnt;

					if (Tracing::trace<IsTF>(__LINE__, subValue < bestValue)) {
						bestValue = subValue;
						bestPos = altPos;

						if (Tracing::trace<IsTF>(__LINE__, subValue < beta)) {
							bestPos = altPos;

							if constexpr (currentNodeType != NodeType::NPV) {
								if (Tracing::trace<IsTF>(__LINE__, dstPV.has_value())) {
									update_pv(dstPV.value(), Move{ altPos }, (ss + 1)->pv);
								}
							}
						}
					}
				}
				altValue = std::clamp(static_cast<std::int64_t>(acc / cnt), static_cast<std::int64_t>(-Values::Win) + ss->ply + 1, static_cast<std::int64_t>(Values::Win) - ss->ply - 1);
				pos.assume_f_pos(actualPos);
				pos.set_alt_pos(actualAltPos);
#endif


				altpr.writer.save(pos, Search::value_to_tt(altValue, ss->ply), altTtHit and altpr.data->is_pv,
								  altValue >= beta ? Bound::AtLeast : altValue > alpha ? Bound::Exact : Bound::AtMost,
								  QuietDepthOffset, Move{ bestPos, Card::None },
								  altTtHit ? altpr.data->m_eval : Values::None, tt.generation());
				pos.set_alt_pos(actualAltPos);
			} else {
				if constexpr (currentNodeType != NodeType::NPV) {
					if (Tracing::trace<IsTF>(__LINE__, dstPV.has_value())) {
						update_pv(dstPV.value(), Move{ ttAltPos }, std::nullopt);
					}
				}
			}
			
			(ss + 1)->pv = dstPV;

			return altValue;
		}
#endif
#ifdef POSITION_OMNISCIENT
		return -qsearch<not IsTF, nextNodeType>(pos, ss + 1, -beta, -alpha);
#endif
	}
}

template Value Search::Worker::qsearch<false, NodeType::PV>(const Position& pos, Search::StackIter ss, Value alpha, Value beta);
template Value Search::Worker::qsearch<false, NodeType::NPV>(const Position& pos, Search::StackIter ss, Value alpha, Value beta);
template Value Search::Worker::qsearch<true, NodeType::PV>(const Position& pos, Search::StackIter ss, Value alpha, Value beta);
template Value Search::Worker::qsearch<true, NodeType::NPV>(const Position& pos, Search::StackIter ss, Value alpha, Value beta);
template Value Search::Worker::search<false, NodeType::PV>(const Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth, bool cutNode);
template Value Search::Worker::search<false, NodeType::NPV>(const Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth, bool cutNode);
template Value Search::Worker::search<true, NodeType::PV>(const Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth, bool cutNode);
template Value Search::Worker::search<true, NodeType::NPV>(const Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth, bool cutNode);

//this technically instantiates all needed functions by itself, however when using link time code generation all functions are generated one after the other, serializing the build
template Value Search::Worker::search_root<NodeType::Root>(const Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth);

#undef ALT_MIN
#undef ALT_AVG

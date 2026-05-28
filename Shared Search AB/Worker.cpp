#include "pch.h"

#include "Worker.h"

#include <intrin.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>

#include <algorithm>
#include <iterator>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "ButterflyHistory.h"
#include "ConditionCheck.h"
#include "Depth.h"
#include "Exceptions.h"
#include "ISearchManager.h"
#include "Info.h"
#include "Move.h"
#include "NodeType.h"
#include "OptionName.h"
#include "OptionsMap.h"
#include "Position.h"
#include "RootMove.h"
#include "Score.h"
#include "SearchManager.h"
#include "SearchStack.h"
#include "SharedState.h"
#include "State.h"
#include "Thread.h"
#include "ThreadPool.h"
#include "TimeTypes.h"
#include "TranspositionTable.h"
#include "Value.h"
#include "pv_config.h"
#include "util.h"


namespace {
	Score no_move_eval(const Position& pos) {
		if (pos.is_finished()) {
			if (pos.is_tf()) {
				switch (pos.state()) {
				case State::FugEscaped:
				case State::NoMovesForAllDets:
					return Values::Win;
				case State::DetsCaughtFug:
				case State::NoMovesForFug:
					return -Values::Win;
				default:
					Exceptions::logic_error();
				}
			} else {
				switch (pos.state()) {
				case State::FugEscaped:
				case State::NoMovesForAllDets:
					return -Values::Win;
				case State::DetsCaughtFug:
				case State::NoMovesForFug:
					return Values::Win;
				default:
					Exceptions::logic_error();
				}
			}
		}
		return Values::Zero;
	}

	template <class Pred>
	void move_to_front(Search::RootMoves& vec, Pred pred) {
		auto it = std::find_if(vec.begin(), vec.end(), pred);

		if (it != vec.end()) {
			std::rotate(vec.begin(), it, it + 1);
		}
	}
}


namespace Search {
	Worker::Worker(SharedState& sharedState, std::unique_ptr<ISearchManager> sm, std::size_t threadId) :
		threadIdx(threadId),
		manager(std::move(sm)),
		eval(sharedState.eval),
		options(sharedState.options),
		threads(sharedState.threads),
		tt(sharedState.tt)
	{
		clear();
	}

	// Reset histories, usually before a new game
	void Worker::clear() {
		mainHistory.clear();
		for (auto& h : lowPlyHistory) {
			h.clear();
		}
		counterMoveHistory.clear();
		continuationHistory.clear();

		for (size_t i = 1; i < reductions.size(); ++i)
			reductions[i] = int(2143 / 100.0 * std::log(i));
	}

	void Worker::start_searching() {

		// Non-main threads go directly to iterative_deepening()
		if (!is_mainthread()) {
			iterative_deepening();
			return;
		}

		main_manager()->tm.init(limits);
		tt.new_search();

		if (rootMoves.empty()) {
			rootMoves.emplace_back(Move{ Move::NoneTag{} });
			main_manager()->updates.onUpdateNoMoves(InfoShort{ 0, no_move_eval(rootPos) });
		} else {
			threads.start_searching();  // start non-main threads
			iterative_deepening();      // main thread start searching
		}

		// When we reach the maximum depth, we can arrive here without a raise of
		// threads.stop. However, if we are pondering or in an infinite search,
		// the UCI protocol states that we shouldn't print the best move before the
		// GUI sends a "stop" or "ponderhit" command. We therefore simply wait here
		// until the GUI sends one of those commands.
		while (not threads.is_stopflag_set() and limits.m_infinite) { _mm_pause(); }  // Busy wait for a stop or a ponder reset

	   // Stop the threads if not already stopped (also raise the stop if
	   // "ponderhit" just reset threads.ponder)
		threads.set_stopflag();

		// Wait until all threads have finished
		threads.wait_for_search_finished();

		Worker* bestThread = this;

		if (static_cast<std::int64_t>(options[OptionName::MultiPV]) == 1 and not limits.m_depth and rootMoves.front().pv().front().not_null())
			bestThread = threads.get_best_thread()->worker.get();

		// Send again PV info if we have a new best thread
		if (bestThread != this)
			main_manager()->pv(*bestThread, threads, tt, bestThread->completedDepth);

		std::stringstream bestmoveStr{};
		std::stringstream pondermoveStr{};

		bestmoveStr << bestThread->rootMoves.front().pv().front();

		if (bestThread->rootMoves.front().pv().size() > 1 or bestThread->rootMoves.front().extract_ponder_from_tt(rootPos, tt))
			pondermoveStr << bestThread->rootMoves.front().pv()[1];

		const std::string bestmove{ bestmoveStr.str() };
		const std::string ponder{ pondermoveStr.str() };

		main_manager()->updates.onBestmove(bestmove, ponder);
	}

	bool Worker::is_mainthread() const {
		return threadIdx == 0;
	}

	void Worker::iterative_deepening() {
		SearchManager* mainThread = (is_mainthread() ? main_manager() : nullptr);

		Depth lastBestMoveDepth = 0;
		Value lastBestScore = -Values::Infinite;
		std::vector<Move> lastBestPV = std::vector{ Move{ Move::NoneTag{} } };

		Value alpha{}, beta{};
		Value bestValue{ -Values::Infinite };
		std::int64_t delta{};

		// Allocate stack with extra size to allow access from (ss - 7) to (ss + 2):
		// (ss - 7) is needed for update_continuation_histories(ss - 1) which accesses (ss - 6),
		// (ss + 2) is needed for initialization of cutOffCnt.
		StackArr stack{};
		const StackIter ss{ stack.begin() + 7 };

		std::for_each(stack.begin(), ss, [&sentinel = continuationHistory.lookup(Move{ Move::NoneTag{} })](Stack& s) {
			s.contHist = &sentinel;
			s.staticEval = Values::None;
		});

		ss->ply = 0;
		ss->staticEval = eval.evaluate_avg_dist(evalAux, rootPos);

		std::size_t multiPV{ static_cast<std::size_t>(static_cast<std::int64_t>(options[OptionName::MultiPV])) };

		multiPV = std::min(multiPV, rootMoves.size());

		int searchAgainCounter = 0;

		//move low ply histories 2 entries further, to simulate going to the next move in a match
		std::for_each(std::shift_left(std::begin(lowPlyHistory), std::end(lowPlyHistory), 2), std::end(lowPlyHistory), [] (ButterflyHistory& lph_) noexcept { lph_.clear(); });

		// Iterative deepening loop until requested to stop or the target depth is reached
		while (++rootDepth < 50 and not threads.is_stopflag_set() and not (limits.m_depth and mainThread and rootDepth > limits.m_depth)) {
			// Save the last iteration's scores before the first PV line is searched and
			// all the move scores except the (new) PV are set to -VALUE_INFINITE.
			for (RootMove& rm : rootMoves)
				rm.update_prev_value();

			std::size_t pvFirst = 0;
			pvLast = 0;

			if (not threads.should_increase_depth())
				searchAgainCounter++;

			// MultiPV loop. We perform a full root search for each PV line
			for (pvIdx = 0; pvIdx < multiPV; ++pvIdx) {
				if (pvIdx == pvLast) {
					pvFirst = pvLast;
					pvLast = rootMoves.size();
				}

				// Reset UCI info selDepth for each depth and each PV line
				selDepth = 0;

				// Reset aspiration window starting size
				if (rootDepth <= 1) {
					alpha = -Values::Infinite;
					beta = Values::Infinite;
					delta = static_cast<std::int64_t>(beta) - static_cast<std::int64_t>(alpha);
				} else {
					delta = 5 + std::abs(std::clamp(static_cast<std::int64_t>(rootMoves.at(pvIdx).mean_squared_value()), 0i64, static_cast<std::int64_t>(std::numeric_limits<int>::max()))) / 12991;
					Value avg = rootMoves[pvIdx].average_value();
					alpha = std::max(avg - delta, -Values::Infinite);
					beta = std::min(avg + delta, Values::Infinite);
				}

				// Start with a small aspiration window and, in the case of a fail
				// high/low, re-search with a bigger window until we don't fail
				// high/low anymore.
				int failedHighCnt = 0;
				while (true) {
					check(alpha < beta, __FILE__, __LINE__);

					// Adjust the effective depth searched, but ensure at least one
					// effective increment for every four searchAgain steps (see issue #2717).
					Depth adjustedDepth = std::max(Depth{ 1 }, rootDepth - Depth{ failedHighCnt - 3 * (searchAgainCounter + 1) / 4 });
					rootDelta = static_cast<std::int64_t>(beta) - static_cast<std::int64_t>(alpha);
					bestValue = search_root<NodeType::Root>(rootPos, ss, alpha, beta, adjustedDepth);

					// Bring the best move to the front. It is critical that sorting
					// is done with a stable algorithm because all the values but the
					// first and eventually the new best one is set to -VALUE_INFINITE
					// and we want to keep the same order for all the moves except the
					// new PV that goes to the front. Note that in the case of MultiPV
					// search the already searched PV lines are preserved.
					std::stable_sort(rootMoves.begin() + pvIdx, rootMoves.begin() + pvLast);

					// If search has been stopped, we break immediately. Sorting is
					// safe because RootMoves is still valid, although it refers to
					// the previous iteration.
					if (threads.is_stopflag_set())
						break;

					// When failing high/low give some update before a re-search. To avoid
					// excessive output that could hang GUIs like Fritz 19, only start
					// at nodes > 10M (rather than depth N, which can be reached quickly)
					if (mainThread && multiPV == 1 && (bestValue <= alpha || bestValue >= beta) and rootDepth >= PV_Min_Depth and nodes.load() >= PV_Min_Nodes)
						main_manager()->pv(*this, threads, tt, rootDepth);

					// In case of failing low/high increase aspiration window and re-search,
					// otherwise exit the loop.
					if (bestValue <= alpha) {
						beta = (alpha + beta) / 2;
						alpha = std::max(bestValue - delta, -Values::Infinite);

						failedHighCnt = 0;
					} else if (bestValue >= beta) {
						beta = std::min(bestValue + delta, Values::Infinite);
						++failedHighCnt;
					} else
						break;

					delta += delta / 3;

					check(alpha >= -Values::Infinite and beta <= Values::Infinite and alpha < beta, __FILE__, __LINE__);
				}

				// Sort the PV lines searched so far and update the GUI
				std::stable_sort(rootMoves.begin() + pvFirst, rootMoves.begin() + pvIdx + 1);

				if (mainThread
					and (threads.is_stopflag_set() or pvIdx + 1 == multiPV or nodes.load() >= PV_Min_Nodes or rootDepth >= PV_Min_Depth)
					// A thread that aborted search can have mated-in/TB-loss PV and
					// score that cannot be trusted, i.e. it can be delayed or refuted
					// if we would have had time to fully search other root-moves. Thus
					// we suppress this output and below pick a proven score/PV for this
					// thread (from the previous iteration).
					&& !(threads.is_search_aborted() && is_loss(rootMoves.front().syi_value()))) {
					main_manager()->trace();
					main_manager()->pv(*this, threads, tt, rootDepth);
				}

				if (threads.is_stopflag_set())
					break;
			}

			if (not threads.is_stopflag_set())
				completedDepth = rootDepth;

			// We make sure not to pick an unproven mated-in score,
			// in case this thread prematurely stopped search (aborted-search).
			if (threads.is_search_aborted() && rootMoves.front().value() != -Values::Infinite && is_loss(rootMoves.front().value())) {
				// Bring the last best move to the front for best thread selection.
				move_to_front(rootMoves, [&lastBestPV = std::as_const(lastBestPV)] (const RootMove& rm) { return rm == lastBestPV.front(); });
				rootMoves.front().set_pv(lastBestPV);
				rootMoves.front().set_value(lastBestScore);
				rootMoves.front().set_syi_value(lastBestScore);
			} else if (rootMoves.front().pv().front() != lastBestPV.front()) {
				lastBestPV.assign_range(rootMoves.front().pv());
				lastBestScore = rootMoves.front().value();
				lastBestMoveDepth = rootDepth;
			}

			if (!mainThread)
				continue;

			// Use part of the gained time from a previous stable move for the current move
			for (const std::unique_ptr<Thread>& th : threads) {
				th->worker->bestMoveChanges = 0;
			}
		}
	}

	Depth Worker::reduction_at(std::size_t idx) const {
		if (idx < reductions.size()) {
			return reductions.at(idx);
		}
		return int(2143 / 100.0 * std::log(idx));
	}

	Depth Worker::reduction(bool i, Depth d, int mn, std::int64_t delta) const {
		const int reductionScale{ reduction_at(d) * reduction_at(mn) };
		return util::narrow<int>(std::clamp<std::int64_t>(reductionScale - delta * 768 / rootDelta + ((not i) ? 1 : 0) * reductionScale * 108ll / 300 + 1168, -std::numeric_limits<int>::max() / 2, std::numeric_limits<int>::max() / 2));
	}

	SearchManager* Worker::main_manager() const {
		check(threadIdx == 0, __FILE__, __LINE__);
		return static_cast<SearchManager*>(manager.get());
	}

	Duration Worker::elapsed_time() const {
		return main_manager()->tm.elapsed_time();
	}
}

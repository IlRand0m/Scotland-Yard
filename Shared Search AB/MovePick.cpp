#include "pch.h"

#include "MovePick.h"

#include <cstdint>

#include <algorithm>
#include <array>
#include <vector>

#include "ButterflyHistory.h"
#include "ConditionCheck.h"
#include "ContinuationHistory.h"
#include "Evaluation.h"
#include "LowPlyHistory.h"
#include "Move.h"
#include "MoveGen.h"
#include "Position.h"
#include "Statistic.h"


namespace {
	/*struct CompFug {
		bool operator()(const MovePick::MoveEval& l, const MovePick::MoveEval& r) const noexcept {
			const bool distRes = l.sumDist < r.sumDist;
			const bool evalRes = l.eval < r.eval;
			const bool evalSame = l.eval == r.eval;
			const bool choose[2] = { evalRes, distRes };
			return choose[evalSame];
		}
	};

	struct CompDet {
		bool operator()(const MovePick::MoveEval& l, const MovePick::MoveEval& r) const noexcept {
			const bool distRes = l.sumDist > r.sumDist;
			const bool evalRes = l.eval < r.eval;
			const bool evalSame = l.eval == r.eval;
			const bool choose[2] = { evalRes, distRes };
			return choose[evalSame];
		}
	};

	struct InvertFug {
		bool operator()(const MovePick::MoveEval& l, const MovePick::MoveEval& r) const noexcept {
			return CompFug{}(r, l);
		}
	};

	struct InvertDet {
		bool operator()(const MovePick::MoveEval& l, const MovePick::MoveEval& r) const noexcept {
			return CompDet{}(r, l);
		}
	};*/

	struct Comp {
		bool operator()(const MovePick::MoveEval& l, const MovePick::MoveEval& r) const noexcept {
			return l.eval < r.eval;
		}
	};
}

namespace MovePick {
	MoveEval::MoveEval() noexcept : m{}, eval{ 0 } {}
	MoveEval::MoveEval(const MoveEval&) noexcept = default;
	MoveEval::MoveEval(MoveEval&&) noexcept = default;
	MoveEval& MoveEval::operator=(const MoveEval&) noexcept = default;
	MoveEval& MoveEval::operator=(MoveEval&&) noexcept = default;
	MoveEval::~MoveEval() noexcept = default;

	MoveEval::MoveEval(Move move, std::int64_t ev) noexcept : m{ move }, eval{ ev } {}


	Regular::Regular(const Evaluation& eval, const Position& pos_, const Move* ttMove_,
					 const ButterflyHistory* bh_, const LowPlyHistory* lph_,
					 const std::array<const ContinuationSubHistory*, 6>* ch_,
					 const Move* counterMove_, int ply_, bool isTF_) :
		eval{ eval }, pos{ pos_ }, bh{ bh_ }, lph{ lph_ }, ch{ ch_ }, ply{ ply_ }, isTF{ isTF_ }
	{
		if (ttMove_ and ttMove_->not_null() and MoveGen::is_legal(pos, *ttMove_)) {
			hasTTMove = true;
			ttMove = *ttMove_;
		}

		if (counterMove_ and counterMove_->not_null() and (hasTTMove ? ttMove != *counterMove_ : true) and MoveGen::is_legal(pos, *counterMove_)) {
			hasCounterMove = true;
			counterMove = *counterMove_;
		}
	}

	Regular::~Regular() noexcept = default;

	Move Regular::next_move(bool skipQuiets) {
		if (not doneTTMove and hasTTMove) {
			doneTTMove = true;
			return ttMove;
		}
		if (not doneCounterMove and hasCounterMove) {
			doneCounterMove = true;
			return counterMove;
		}
		if (not doneMoveGen) {
			doneMoveGen = true;
			for (const Move& move : MoveGen::moves(pos)) {
				if (hasTTMove and move == ttMove) {
					continue;
				} else if (hasCounterMove and move == counterMove) {
					continue;
				} else {
					moves.emplace_back(move, score(move, ply));
					/*if (isTF) {
						std::push_heap(moves.begin(), moves.end(), CompFug{});
					} else {
						std::push_heap(moves.begin(), moves.end(), CompDet{});
					}*/
					std::push_heap(moves.begin(), moves.end(), Comp{});
				}
			}
			/*if (isTF) {
				std::sort(moves.begin(), moves.end(), CompFug{});
			} else {
				std::sort(moves.begin(), moves.end(), CompDet{});
			}*/
			check(doneTTMove or doneCounterMove or not moves.empty(), __FILE__, __LINE__);
		}
		if (skipQuiets) {
			if (not doneCurrentDist) {
				doneCurrentDist = true;
				currentSumDist = eval.current_dist(pos);
				currentMinDist = eval.current_min_dist(pos);
			}
			while (not moves.empty()) {
				/*if (isTF) {
					std::pop_heap(moves.begin(), moves.end(), CompFug{});
				} else {
					std::pop_heap(moves.begin(), moves.end(), CompDet{});
				}*/
				std::pop_heap(moves.begin(), moves.end(), Comp{});
				const Move result{ moves.back().m };
				moves.pop_back();

				const unsigned afterSumDist{ eval.dist_after(pos, result) };
				const unsigned afterMinDist{ eval.min_dist_after(pos, result) };

				const bool returnCondition{ isTF ?
					(afterMinDist > 1 and afterMinDist > currentMinDist and afterSumDist > currentSumDist) :
					(afterMinDist == 0 or (afterMinDist < 2 and afterMinDist < currentMinDist and afterSumDist < currentSumDist)) };

				if (returnCondition) {
					return result;
				}
			}
		} else {
			if (not moves.empty()) {
				/*if (isTF) {
					std::pop_heap(moves.begin(), moves.end(), CompFug{});
				} else {
					std::pop_heap(moves.begin(), moves.end(), CompDet{});
				}*/
				std::pop_heap(moves.begin(), moves.end(), Comp{});
				const Move result{ moves.back().m };
				moves.pop_back();
				return result;
			}
		}
		return Move{ Move::NoneTag{} };
	}

	std::int64_t Regular::score(const Move& m, int ply_) const {
		std::int64_t result{ 0 };
		if (bh != nullptr) {
			const Statistic* stat{ bh->clookup(m) };
			result += stat != nullptr ? static_cast<std::int64_t>(*stat) : 0;
		}
		if (ch != nullptr) {
			const ContinuationSubHistory* ch0{ ch->at(0) };
			if (ch0 != nullptr) {
				const Statistic* stat{ ch0->clookup(m) };
				result += stat != nullptr ? 2 * static_cast<std::int64_t>(*stat) : 0;
			}

			const ContinuationSubHistory* ch1{ ch->at(1) };
			if (ch1 != nullptr) {
				const Statistic* stat{ ch1->clookup(m) };
				result += stat != nullptr ? static_cast<std::int64_t>(*stat) : 0;
			}

			const ContinuationSubHistory* ch2{ ch->at(2) };
			if (ch2 != nullptr) {
				const Statistic* stat{ ch2->clookup(m) };
				result += stat != nullptr ? static_cast<std::int64_t>(*stat) : 0;
			}

			const ContinuationSubHistory* ch3{ ch->at(3) };
			if (ch3 != nullptr) {
				const Statistic* stat{ ch3->clookup(m) };
				result += stat != nullptr ? static_cast<std::int64_t>(*stat) : 0;
			}

			const ContinuationSubHistory* ch4{ ch->at(4) };
			if (ch4 != nullptr) {
				const Statistic* stat{ ch4->clookup(m) };
				result += stat != nullptr ? static_cast<std::int64_t>(*stat) : 0;
			}

			const ContinuationSubHistory* ch5{ ch->at(5) };
			if (ch5 != nullptr) {
				const Statistic* stat{ ch5->clookup(m) };
				result += stat != nullptr ? static_cast<std::int64_t>(*stat) : 0;
			}
		}
		if (lph != nullptr) {
			if (ply_ < int{ LowPlyHistoryDepth }) {
				const ButterflyHistory& lphref{ (*lph)[ply_] };
				const Statistic* stat{ lphref.clookup(m) };
				result += stat != nullptr ? 6 * static_cast<std::int64_t>(*stat) : 0;
			}
		}
		return result;
	}



	Quiet::Quiet(const Evaluation& eval, const Position& pos, const Move* ttMove,
				 const ButterflyHistory* bh, const LowPlyHistory* lph,
				 const std::array<const ContinuationSubHistory*, 6>* ch,
				 const Move* counterMove, int ply, bool isTF) :
		eval{ eval }, pos{ pos }, bh{ bh }, lph{ lph }, ch{ ch }, ply{ ply }, isTF{ isTF }
	{
		if (eval.current_min_dist(pos) == 1) {
			if (ttMove && ttMove->not_null() && MoveGen::is_legal(pos, *ttMove) and improves_dist(*ttMove)) {
				hasTTMove = true;
				this->ttMove = *ttMove;
			}

			if (counterMove && counterMove->not_null() && (hasTTMove ? this->ttMove != *counterMove : true) && MoveGen::is_legal(pos, *counterMove) and improves_dist(*counterMove)) {
				hasCounterMove = true;
				this->counterMove = *counterMove;
			}
		} else {
			moves.clear();
			doneMoveGen = true;//skip generating any moves
		}
	}

	Quiet::~Quiet() noexcept = default;

	Move Quiet::next_move() {
		if (not doneTTMove and hasTTMove) {
			doneTTMove = true;
			return ttMove;
		}
		if (not doneCounterMove and hasCounterMove) {
			doneCounterMove = true;
			return counterMove;
		}
		if (not doneMoveGen) {
			doneMoveGen = true;
			for (const Move& move : MoveGen::moves(pos)) {
				if (hasTTMove and move == ttMove) {
					continue;
				} else if (hasCounterMove and move == counterMove) {
					continue;
				} else if (improves_dist(move)) {
					moves.emplace_back(move, score(move));
					/*if (isTF) {
						std::push_heap(moves.begin(), moves.end(), CompFug{});
					} else {
						std::push_heap(moves.begin(), moves.end(), CompDet{});
					}*/
					std::push_heap(moves.begin(), moves.end(), Comp{});
				}
			}
			/*if (isTF) {
				std::sort(moves.begin(), moves.end(), CompFug{});
			} else {
				std::sort(moves.begin(), moves.end(), CompDet{});
			}*/
		}
		if (not moves.empty()) {
			/*if (isTF) {
				std::pop_heap(moves.begin(), moves.end(), CompFug{});
			} else {
				std::pop_heap(moves.begin(), moves.end(), CompDet{});
			}*/
			std::pop_heap(moves.begin(), moves.end(), Comp{});
			const Move result{ moves.back().m };
			moves.pop_back();
			return result;
		}
		return Move{ Move::NoneTag{} };
	}

	std::int64_t Quiet::score(const Move& m) const {
		std::int64_t result{ 0 };
		if (bh != nullptr) {
			const Statistic* stat{ bh->clookup(m) };
			result += stat != nullptr ? static_cast<std::int64_t>(*stat) : 0;
		}
		if (ch != nullptr) {
			const ContinuationSubHistory* ch0{ ch->at(0) };
			if (ch0 != nullptr) {
				const Statistic* stat{ ch0->clookup(m) };
				result += stat != nullptr ? 2 * static_cast<std::int64_t>(*stat) : 0;
			}

			const ContinuationSubHistory* ch1{ ch->at(1) };
			if (ch1 != nullptr) {
				const Statistic* stat{ ch1->clookup(m) };
				result += stat != nullptr ? static_cast<std::int64_t>(*stat) : 0;
			}

			const ContinuationSubHistory* ch3{ ch->at(3) };
			if (ch3 != nullptr) {
				const Statistic* stat{ ch3->clookup(m) };
				result += stat != nullptr ? static_cast<std::int64_t>(*stat) : 0;
			}

			const ContinuationSubHistory* ch5{ ch->at(5) };
			if (ch5 != nullptr) {
				const Statistic* stat{ ch5->clookup(m) };
				result += stat != nullptr ? static_cast<std::int64_t>(*stat) : 0;
			}
		}
		if (lph != nullptr) {
			if (ply < int{ LowPlyHistoryDepth }) {
				const ButterflyHistory& lphref{ (*lph)[ply] };
				const Statistic* stat{ lphref.clookup(m) };
				result += stat != nullptr ? 6 * static_cast<std::int64_t>(*stat) : 0;
			}
		}
		return result;
	}

	bool Quiet::improves_dist(Move m) const {
		return isTF ? eval.min_dist_after(pos, m) > 1 : eval.min_dist_after(pos, m) == 0;
	}
}

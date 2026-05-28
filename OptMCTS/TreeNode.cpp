#include "pch.h"
#include "TreeNode.h"

#include <cmath>
#include <cstdint>

#include <algorithm>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

#include <gsl/span>

#include "AltPosHelper.h"
#include "AltPosIterator.h"
#include "BestMoveSelectionPolicy.h"
#include "ConditionCheck.h"
#include "Evaluation.h"
#include "Exceptions.h"
#include "Move.h"
#include "MoveGen.h"
#include "NodeIteratorHelper.h"
#include "NodeType.h"
#include "Position.h"
#include "SearchTree.h"
#include "State.h"
#include "Value.h"


namespace {
	constexpr unsigned SamplesBeforeExpand = 10;

	constexpr float erfinv(float p) noexcept {
		constexpr float a[6] = { -3.969683028665376e+01f, 2.209460984245205e+02f, -2.759285104469687e+02f,
			1.383577518672690e+02f, -3.066479806614716e+01f, 2.506628277459239e+00f };

		constexpr float b[5] = { -5.447609879822406e+01f, 1.615858368580409e+02f, -1.556989798598866e+02f,
			6.680131188771972e+01f, -1.328068155288572e+01f };

		constexpr float c[6] = { -7.784894002430293e-03f, -3.223964580411365e-01f, -2.400758277161838e+00f,
			-2.549732539343734e+00f, 4.374664141464968e+00f, 2.938163982698783e+00f };

		constexpr float d[4] = { 7.784695709041462e-03f, 3.224671290700398e-01f, 2.445134137142996e+00f,
			3.754408661907416e+00f };

		constexpr float p_low = 0.02425f;
		constexpr float p_high = 1 - p_low;

		if (0 < p && p < p_low) {
			const float q{ std::sqrt(-2 * std::log(p)) };
			return (((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
				((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1);
		}

		if (p_low <= p && p <= p_high) {
			const float q{ p - 0.5f };
			const float r{ q * q };
			return (((((a[0] * r + a[1]) * r + a[2]) * r + a[3]) * r + a[4]) * r + a[5]) * q /
				(((((b[0] * r + b[1]) * r + b[2]) * r + b[3]) * r + b[4]) * r + 1);
		}

		if (p_high < p && p < 1) {
			const float q{ std::sqrt(-2 + std::log10(1 - p)) };
			return -(((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) /
				((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1);
		}

		std::unreachable();
	}

	constexpr float probit(float p) noexcept {
		return erfinv(p);
		//return std::numbers::sqrt2_v<float> * erfinv(2 * p - 1);
	}

	constexpr float DesiredAccuracyProbability = 0.95f;
	constexpr float Alpha = 1 - DesiredAccuracyProbability;
	constexpr float Z = probit(1 - Alpha / 2);

	float calc_term1(float n, float p) noexcept {
		return 2 * n * p + Z * Z;
	}

	float calc_term2(float n, float p) noexcept {
		return Z * std::sqrt(std::max(Z * Z - 1 / n + 4 * n * p * (1 - p) + (4 * p - 2), 0.0f)) + 1;
	}

	struct Bounds {
	public:
		float upperbound;
		float lowerbound;
	};

	Bounds calc_bounds(float n, float p) noexcept {
		const float t1{ calc_term1(n, p) };
		const float t2{ calc_term2(n, p) };
		const float ub{ std::min(1.f, (t1 + t2) / (2 * (n + Z * Z))) };
		const float lb{ std::max(0.f, (t1 - t2) / (2 * (n + Z * Z))) };
		return { ub, lb };
	}

	struct ChildInfo {
	public:
		std::vector<std::size_t>::const_iterator iter = {};
		std::size_t index = 0;
		float chooseScore = 0;
		float lowerBound = 0;
		float upperBound = 0;
		float winRate = 0;
		std::size_t explorations = 0;
	};
}

TreeNode::TreeNode(const Position& pos, NodeType type)
	: type{ type }, curPos{ pos }
{
	check(type == NodeType::RootFug || type == NodeType::RootDet, __FILE__, __LINE__);
}

TreeNode::TreeNode(const Position& pos, NodeType type, std::size_t myParent)
	: parentIndices{ myParent }, type{ type }, curPos{ pos }
{
	check(type == NodeType::UnexploredAlt || type == NodeType::UnexploredDet || type == NodeType::UnexploredFug, __FILE__, __LINE__);
}

void TreeNode::root_setup(SearchTree& st, std::size_t myIndex, gsl::span<const Move> moves) {
	check(type == NodeType::RootFug || type == NodeType::RootDet, __FILE__, __LINE__);

	if (type == NodeType::RootFug) {
		childrenIndices = st.map_children_fug(myIndex, curPos, moves, NodeType::UnexploredDet);
	} else if (type == NodeType::RootDet) {
		childrenIndices = st.map_children_det(myIndex, curPos, moves, NodeType::UnexploredAlt);
	} else {
		Exceptions::logic_error();
	}
	possibleMoves.assign(moves.begin(), moves.end());
	childExists.resize(moves.size(), true);
}

void TreeNode::explore(SearchTree& st, std::size_t myIndex) {
	check(type != NodeType::None, __FILE__, __LINE__);

	switch (type) {
	case NodeType::RootFug:
	case NodeType::UnexploredFug:
	case NodeType::PreExpandFug:
	case NodeType::CentralFug:
	case NodeType::LeafFug:
		explore_child_fug(st, myIndex);
		return;
	case NodeType::RootDet:
	case NodeType::UnexploredDet:
	case NodeType::PreExpandDet:
	case NodeType::CentralDet:
	case NodeType::LeafDet:
		explore_child_det(st, myIndex);
		return;
	case NodeType::UnexploredAlt:
	case NodeType::PreExpandAlt:
	case NodeType::CentralAlt:
	case NodeType::LeafAlt:
		explore_child_alt(st, myIndex);
		return;
	default:
		break;
	}
	Exceptions::logic_error();
}

void TreeNode::add_parent(std::size_t parentIndex) {
	//keep parents unique
	//this way, updating each one will cause them to only look at all children once
	//since we are no longer just looking at the average of the subtree but the max/min
	const auto iter{ std::upper_bound(parentIndices.begin(), parentIndices.end(), parentIndex) };
	if (iter == parentIndices.end() or *iter != parentIndex) {
		parentIndices.emplace(iter, parentIndex);
	}
}

Move TreeNode::get_best_move(const SearchTree& st, std::size_t myIndex, BestMoveSelectionPolicy policy) const {
	check(type == NodeType::RootFug || type == NodeType::RootDet, __FILE__, __LINE__);

	print_info(st, myIndex, policy, Move{ Move::NoneTag{} }, 0ui8);

	return possibleMoves.at(std::distance(childrenIndices.begin(), std::find(childrenIndices.begin(), childrenIndices.end(), select_child(st, policy))));
}

void TreeNode::pv(const SearchTree& st, BestMoveSelectionPolicy policy) const {
	if (type == NodeType::UnexploredFug or type == NodeType::UnexploredDet or type == NodeType::UnexploredAlt
		or type == NodeType::LeafFug or type == NodeType::LeafDet or type == NodeType::LeafAlt) {
		return;
	}

	const std::size_t idx{ select_child(st, policy) };
	const std::size_t offset{ static_cast<std::size_t>(std::distance(childrenIndices.begin(), std::find(childrenIndices.begin(), childrenIndices.end(), idx))) };

	if (type == NodeType::RootFug || type == NodeType::PreExpandFug || type == NodeType::CentralFug || type == NodeType::LeafFug || type == NodeType::CentralDecidedFug) {
		std::cout << ' ' <<  possibleMoves.at(offset);
	} else if (type == NodeType::RootDet || type == NodeType::PreExpandDet || type == NodeType::CentralDet || type == NodeType::LeafDet || type == NodeType::CentralDecidedDet) {
		std::cout << ' ' << possibleMoves.at(offset);
	} else if (type == NodeType::PreExpandAlt || type == NodeType::CentralAlt || type == NodeType::LeafAlt || type == NodeType::CentralDecidedAlt) {
		std::cout << ' ' << 1+possibleAltPos.at(offset);
	} else {
		return;
	}

	if (childExists.at(offset)) {
		st.node_at(idx).pv(st, policy);
	}
}

float TreeNode::get_choose_score() const {
	check(type != NodeType::None, __FILE__, __LINE__);

	//const float q{ (score.upperBound + score.lowerBound) / 2 };
	const float q{ score.upperBound };
	const float logitQ{ std::log(q / (1 - q)) };
	const float logitChoose{ logitQ + 1.0f * (score.upperBound - score.lowerBound) };
	float choose{ (std::tanh(logitChoose / 2) + 1) / 2 };

	if (type == NodeType::CentralDecidedFug or type == NodeType::CentralDecidedDet or type == NodeType::CentralDecidedAlt) {
		choose -= 1;
	}

	return choose;
}

float TreeNode::get_lower_bound() const {
	check(type != NodeType::None, __FILE__, __LINE__);

	return score.lowerBound;
}

float TreeNode::get_upper_bound() const {
	check(type != NodeType::None, __FILE__, __LINE__);

	return score.upperBound;
}

float TreeNode::get_win_rate() const {
	check(type != NodeType::None, __FILE__, __LINE__);

	return score.winprob;
}

std::size_t TreeNode::get_explorations() const {
	check(type != NodeType::None, __FILE__, __LINE__);

	return score.tries;
}

void TreeNode::explore_child_fug(SearchTree& st, std::size_t myIndex) {
	check(type == NodeType::RootFug or type == NodeType::UnexploredFug or
		  type == NodeType::PreExpandFug or type == NodeType::CentralFug or
		  type == NodeType::LeafFug or type == NodeType::CentralDecidedFug, __FILE__, __LINE__);

	if (type == NodeType::UnexploredFug) {
		initial_explore_fug();
	}
	if (type == NodeType::LeafFug) {
		explore_leaf_fug(st);
		return;
	}
	if (type == NodeType::PreExpandFug) {
		explore_preexpand_fug(st);
		return;
	}
	if (type == NodeType::CentralDecidedFug) {
		score.tries += 1;
		update_fug(st);
		return;
	}
	explore_central_fug(st, myIndex);
}

void TreeNode::explore_child_det(SearchTree& st, std::size_t myIndex) {
	check(type == NodeType::RootDet or type == NodeType::UnexploredDet or
		  type == NodeType::PreExpandDet or type == NodeType::CentralDet or
		  type == NodeType::LeafDet or type == NodeType::CentralDecidedDet, __FILE__, __LINE__);

	if (type == NodeType::UnexploredDet) {
		initial_explore_det();
	}
	if (type == NodeType::LeafDet) {
		explore_leaf_det(st);
		return;
	}
	if (type == NodeType::PreExpandDet) {
		explore_preexpand_det(st);
		return;
	}
	if (type == NodeType::CentralDecidedDet) {
		score.tries += 1;
		update_det(st);
		return;
	}
	explore_central_det(st, myIndex);
}

void TreeNode::explore_child_alt(SearchTree& st, std::size_t myIndex) {
	check(type == NodeType::UnexploredAlt or type == NodeType::PreExpandAlt or
		  type == NodeType::CentralAlt or type == NodeType::LeafAlt or
		  type == NodeType::CentralDecidedAlt, __FILE__, __LINE__);

	if (type == NodeType::UnexploredAlt) {
		initial_explore_alt();
	}
	if (type == NodeType::LeafAlt) {
		explore_leaf_alt(st);
		return;
	}
	if (type == NodeType::PreExpandAlt) {
		explore_preexpand_alt(st);
		return;
	}
	if (type == NodeType::CentralDecidedAlt) {
		score.tries += 1;
		update_alt(st);
		return;
	}
	explore_central_alt(st, myIndex);
}

void TreeNode::initial_explore_fug() {
	check(type == NodeType::UnexploredFug, __FILE__, __LINE__);

	//this is in relation to altpos step, we can do no inversion here
	if (curPos.is_finished()) {
		type = NodeType::LeafFug;
		score.tries = 0;
		switch (curPos.state()) {
		case State::FugEscaped:
		case State::NoMovesForAllDets:
			score.winprob = 1;
			score.upperBound = 1;
			score.lowerBound = 1;
			isLeafWin = true;
			return;
		case State::DetsCaughtFug:
		case State::NoMovesForFug:
			score.winprob = 0;
			score.upperBound = 0;
			score.lowerBound = 0;
			isLeafWin = false;
			return;
		default:
			break;
		}
		Exceptions::logic_error();
	} else {
		type = NodeType::PreExpandFug;
		const std::vector<Move> moves{ MoveGen::moves(curPos) };
		possibleMoves.assign(moves.begin(), moves.end());
		childrenIndices.resize(moves.size(), 0);
		childExists.resize(moves.size(), false);
	}
}

void TreeNode::initial_explore_det() {
	check(type == NodeType::UnexploredDet, __FILE__, __LINE__);

	//this is in relation to fug step, so inversion
	if (curPos.is_finished()) {
		//we might just happen to catch fug, but we need to consider alt pos too!
		//this is only a leaf if no other alternative position exists
		//or this is an end not caused by a catch
		if (curPos.amount_possible_flocations() > 1 and curPos.state() == State::DetsCaughtFug) {
			type = NodeType::CentralDet;
			const std::vector<Move> moves{ MoveGen::moves(curPos) };
			possibleMoves.assign(moves.begin(), moves.end());
			childrenIndices.resize(moves.size(), 0);
			childExists.resize(moves.size(), false);
		} else {
			type = NodeType::LeafDet;
			score.tries = 0;
			switch (curPos.state()) {
			case State::DetsCaughtFug:
			case State::NoMovesForFug:
				score.winprob = 0;
				score.upperBound = 0;
				score.lowerBound = 0;
				isLeafWin = false;
				return;
			case State::FugEscaped:
			case State::NoMovesForAllDets:
				score.winprob = 1;
				score.upperBound = 1;
				score.lowerBound = 1;
				isLeafWin = true;
				return;
			default:
				break;
			}
			Exceptions::logic_error();
		}
	} else {
		type = NodeType::PreExpandDet;
		const std::vector<Move> moves{ MoveGen::moves(curPos) };
		possibleMoves.assign(moves.begin(), moves.end());
		childrenIndices.resize(moves.size(), 0);
		childExists.resize(moves.size(), false);
	}
}

void TreeNode::initial_explore_alt() {
	check(type == NodeType::UnexploredAlt, __FILE__, __LINE__);

	//this is in relation to det step, so inversion
	if (curPos.is_finished()) {
		type = NodeType::LeafAlt;
		score.tries = 0;
		switch (curPos.state()) {
		case State::DetsCaughtFug:
		case State::NoMovesForFug:
			score.winprob = 1;
			score.upperBound = 1;
			score.lowerBound = 1;
			isLeafWin = true;
			return;
		case State::FugEscaped:
		case State::NoMovesForAllDets:
			score.winprob = 0;
			score.upperBound = 0;
			score.lowerBound = 0;
			isLeafWin = false;
			return;
		default:
			break;
		}
		Exceptions::logic_error();
	} else {
		type = NodeType::PreExpandAlt;
		AltPosHelper aph{ curPos.alt_pos() };
		possibleAltPos.assign(aph.begin(), aph.end());
		childrenIndices.resize(possibleAltPos.size(), 0);
		childExists.resize(possibleAltPos.size(), false);
	}
}

void TreeNode::explore_leaf_fug(SearchTree& st) {
	check(type == NodeType::LeafFug, __FILE__, __LINE__);

	score.tries += 1;
	update_fug(st);
}

void TreeNode::explore_leaf_det(SearchTree& st) {
	check(type == NodeType::LeafDet, __FILE__, __LINE__);

	score.tries += 1;
	update_det(st);
}

void TreeNode::explore_leaf_alt(SearchTree& st) {
	check(type == NodeType::LeafAlt, __FILE__, __LINE__);

	score.tries += 1;
	update_alt(st);
}

void TreeNode::explore_preexpand_fug(SearchTree& st) {
	check(type == NodeType::PreExpandFug, __FILE__, __LINE__);

	const Value value{ st.get_eval().evaluate_avg_dist(st.get_aux(), curPos) };
	smallWinProbability += (Evaluation::value_to_winprobability(value) - smallWinProbability) / ++smallVisits;

	if (smallVisits >= SamplesBeforeExpand) {
		type = NodeType::CentralFug;
	}

	update_fug(st);
}

void TreeNode::explore_preexpand_det(SearchTree& st) {
	check(type == NodeType::PreExpandDet, __FILE__, __LINE__);

	const Value value{ -st.get_eval().evaluate_avg_dist(st.get_aux(), curPos) };//invert since value will be in relation to fug step
	smallWinProbability += (Evaluation::value_to_winprobability(value) - smallWinProbability) / ++smallVisits;

	if (smallVisits >= SamplesBeforeExpand) {
		type = NodeType::CentralDet;
	}

	update_det(st);
}

void TreeNode::explore_preexpand_alt(SearchTree& st) {
	check(type == NodeType::PreExpandAlt, __FILE__, __LINE__);

	const Value value{ -st.get_eval().evaluate_avg_dist(st.get_aux(), curPos) };//invert since value will be in relation to det step
	smallWinProbability += (Evaluation::value_to_winprobability(value) - smallWinProbability) / ++smallVisits;

	if (smallVisits >= SamplesBeforeExpand) {
		type = NodeType::CentralAlt;
	}

	update_alt(st);
}

void TreeNode::explore_central_fug(SearchTree& st, std::size_t myIndex) {
	check((type == NodeType::RootFug and not curPos.is_finished()) || type == NodeType::CentralFug, __FILE__, __LINE__);

	//this is in relation to altpos step, we can do no inversion here, but we get result from det step, so inversion there
	const std::size_t chosenChildIdx{ pick_child(st, myIndex) };
	if (not childExists.at(chosenChildIdx)) {
		//child does not exist yet, create it and potentially read transposition information
		const std::size_t childIdx{ st.map_child_fug(myIndex, curPos, possibleMoves.at(chosenChildIdx), NodeType::UnexploredDet) };
		childrenIndices.at(chosenChildIdx) = childIdx;
		childExists.at(chosenChildIdx) = true;
		//no need to update self if the node already existed, we get updated anyway when upstream passes this
		//if (st.node_at(childIdx).score.tries != 0) {
		//	//do an inversion here, this comes from det node
		//	const std::size_t nWins{ st.node_at(childIdx).score.wins };
		//	const std::size_t nTries{ st.node_at(childIdx).score.tries };
		//	const std::size_t rWins{ nTries - nWins };
		//	for (std::size_t i{ 0 }; i < nTries; ++i) {
		//		update_fug(st, myIndex, i < rWins);
		//	}
		//}
	}

	//further explore chosen child
	st.node_at(childrenIndices.at(chosenChildIdx)).explore_child_det(st, childrenIndices.at(chosenChildIdx));
}

void TreeNode::explore_central_det(SearchTree& st, std::size_t myIndex) {
	//this is in relation to fug step, we have to do inversion here, but we get result from altpos step, so inversion there
	const std::size_t chosenChildIdx{ pick_child(st, myIndex) };
	if (not childExists.at(chosenChildIdx)) {
		//child does not exist yet, create it and potentially read transposition information
		const std::size_t childIdx{ st.map_child_det(myIndex, curPos, possibleMoves.at(chosenChildIdx), NodeType::UnexploredAlt) };
		childrenIndices.at(chosenChildIdx) = childIdx;
		childExists.at(chosenChildIdx) = true;
		//if (st.node_at(childIdx).score.tries != 0) {
		//	//do an inversion here, this comes from alt node
		//	const std::size_t nWins{ st.node_at(childIdx).score.wins };
		//	const std::size_t nTries{ st.node_at(childIdx).score.tries };
		//	const std::size_t rWins{ nTries - nWins };
		//	for (std::size_t i{ 0 }; i < nTries; ++i) {
		//		update_det(st, myIndex, i < rWins);
		//	}
		//}
	}

	//further explore chosen child
	st.node_at(childrenIndices.at(chosenChildIdx)).explore_child_alt(st, childrenIndices.at(chosenChildIdx));
}

void TreeNode::explore_central_alt(SearchTree& st, std::size_t myIndex) {
	//this is in relation to det step, we have to do inversion here, but we get result from fug step, so no inversion there
	const std::size_t chosenChildIdx{ pick_child(st, myIndex) };
	if (not childExists.at(chosenChildIdx)) {
		//child does not exist yet, create it and potentially read transposition information
		const std::size_t childIdx{ st.map_child_alt(myIndex, curPos, possibleAltPos.at(chosenChildIdx), NodeType::UnexploredFug) };
		childrenIndices.at(chosenChildIdx) = childIdx;
		childExists.at(chosenChildIdx) = true;
		//if (st.node_at(childIdx).score.tries != 0) {
		//	//do no inversion here, this comes from fug node
		//	const std::size_t nWins{ st.node_at(childIdx).score.wins };
		//	const std::size_t nTries{ st.node_at(childIdx).score.tries };
		//	for (std::size_t i{ 0 }; i < nTries; ++i) {
		//		update_alt(st, myIndex, i < nWins);
		//	}
		//}
	}
	//further explore chosen child
	st.node_at(childrenIndices.at(chosenChildIdx)).explore_child_fug(st, childrenIndices.at(chosenChildIdx));
}

void TreeNode::update_fug(SearchTree& st) {
	//do NOT invert own evaluation so alt step picks the actually best one
	check(type == NodeType::RootFug or type == NodeType::PreExpandFug or
		  type == NodeType::CentralFug or type == NodeType::LeafFug or
		  type == NodeType::CentralDecidedFug, __FILE__, __LINE__);

	//if we are in a leafnode just skip
	//this current nodes score.tries is the sum of all children tries+their smallVisits+our own smallVisits
	//our own win probability is the maximum of all the children win probabilities
	//this is then mixed with our own smallWinProbability
	//if we have no children yet, it is just smallWinProbability
	//otherwise, it is a weighted average equal to the ratio of all children visits to our smallVisits

	if (type != NodeType::LeafFug and type != NodeType::CentralDecidedFug) {
		bool anyWin{ false };
		bool allLose{ true };

		score.tries = 0;
		score.winprob = 0;
		for (std::size_t i{ 0 }; i < childrenIndices.size(); ++i) {
			if (childExists.at(i)) {
				const TreeNode& child{ st.node_at(childrenIndices.at(i)) };
				score.tries += child.score.tries + child.smallVisits;
				score.winprob = std::min(score.winprob, child.score.winprob);

				if (child.type == NodeType::LeafDet or child.type == NodeType::CentralDecidedDet) {
					if (child.score.lowerBound == 1) {
						anyWin = true;
					}
					if (child.score.upperBound != 0) {
						allLose = false;
					}
				} else {
					allLose = false;
				}
			} else {
				allLose = false;
			}
		}
		if (score.tries == 0) {
			score.winprob = smallWinProbability;
		} else {
			const float div{ static_cast<float>(score.tries + smallVisits) };
			score.winprob = score.tries / div * score.winprob + smallVisits / div * smallWinProbability;
		}
		score.tries += smallVisits;

		//finally, we set out upper and lower bounds
		if (type != NodeType::CentralDecidedFug) {
			if (anyWin or allLose) {
				if (type != NodeType::RootFug) {
					type = NodeType::CentralDecidedFug;
				}
				if (anyWin) {
					score.winprob = 1;
					score.upperBound = 1;
					score.lowerBound = 1;
				}
				if (allLose) {
					score.winprob = 0;
					score.upperBound = 0;
					score.lowerBound = 0;
				}
			} else {
				auto [ub, lb] = calc_bounds(static_cast<float>(score.tries), score.winprob);
				score.upperBound = std::max(ub, score.winprob);
				score.lowerBound = std::min(lb, score.winprob);
			}
		}
	}

	//signal all parents to update as well
	for (const std::size_t parent : parentIndices) {
		st.node_at(parent).update_alt(st);
	}
}

void TreeNode::update_det(SearchTree& st) {
	//invert own evaluation so fug step picks the actually best one
	check(type == NodeType::RootDet or type == NodeType::PreExpandDet or
		  type == NodeType::CentralDet or type == NodeType::LeafDet or
		  type == NodeType::CentralDecidedDet, __FILE__, __LINE__);

	//if we are in a leafnode just skip
	//this current nodes score.tries is the sum of all children tries+their smallVisits+our own smallVisits
	//our own win probability is the maximum of all the children win probabilities
	//this is then mixed with our own smallWinProbability
	//if we have no children yet, it is just smallWinProbability
	//otherwise, it is a weighted average equal to the ratio of all children visits to our smallVisits
	//since we are inverting for fug step, we must take the minimums

	if (type != NodeType::LeafDet and type != NodeType::CentralDecidedDet) {
		bool anyWin{ false };
		bool allLose{ true };

		score.tries = 0;
		score.winprob = 1;
		for (std::size_t i{ 0 }; i < childrenIndices.size(); ++i) {
			if (childExists.at(i)) {
				const TreeNode& child{ st.node_at(childrenIndices.at(i)) };
				score.tries += child.score.tries + child.smallVisits;
				score.winprob = std::min(score.winprob, 1 - child.score.winprob);

				if (child.type == NodeType::LeafAlt or child.type == NodeType::CentralDecidedAlt) {
					if (child.score.lowerBound == 1) {
						anyWin = true;
					}
					if (child.score.upperBound != 0) {
						allLose = false;
					}
				} else {
					allLose = false;
				}
			} else {
				allLose = false;
			}
		}
		if (score.tries == 0) {
			score.winprob = smallWinProbability;
		} else {
			const float div{ static_cast<float>(score.tries + smallVisits) };
			score.winprob = score.tries / div * score.winprob + smallVisits / div * smallWinProbability;
		}
		score.tries += smallVisits;

		//finally, we set out upper and lower bounds
		if (type != NodeType::CentralDecidedDet) {
			if (anyWin or allLose) {
				if (type != NodeType::RootDet) {
					type = NodeType::CentralDecidedDet;
				}
				if (anyWin) {
					score.winprob = 0;
					score.upperBound = 0;
					score.lowerBound = 0;
				}
				if (allLose) {
					score.winprob = 1;
					score.upperBound = 1;
					score.lowerBound = 1;
				}
			} else {
				auto [ub, lb] = calc_bounds(static_cast<float>(score.tries), score.winprob);
				score.upperBound = std::max(ub, score.winprob);
				score.lowerBound = std::min(lb, score.winprob);
			}
		}
	}

	//signal all parents to update as well
	for (const std::size_t parent : parentIndices) {
		st.node_at(parent).update_fug(st);
	}
}

void TreeNode::update_alt(SearchTree& st) {
	//invert own evaluation so det step picks the actually best one
	check(type == NodeType::PreExpandAlt or type == NodeType::CentralAlt or
		  type == NodeType::LeafAlt or type == NodeType::CentralDecidedAlt, __FILE__, __LINE__);

	//if we are in a leafnode just skip
	//this current nodes score.tries is the sum of all children tries+their smallVisits+our own smallVisits
	//our own win probability is the maximum of all the children win probabilities
	//this is then mixed with our own smallWinProbability
	//if we have no children yet, it is just smallWinProbability
	//otherwise, it is a weighted average equal to the ratio of all children visits to our smallVisits
	//since we are inverting for det step, we must take the minimums

	if (type != NodeType::LeafAlt and type != NodeType::CentralDecidedAlt) {
		bool anyWin{ false };
		bool allLose{ true };

		score.tries = 0;
		score.winprob = 1;
		for (std::size_t i{ 0 }; i < childrenIndices.size(); ++i) {
			if (childExists.at(i)) {
				const TreeNode& child{ st.node_at(childrenIndices.at(i)) };
				score.tries += child.score.tries + child.smallVisits;
				score.winprob = std::min(score.winprob, 1 - child.score.winprob);

				if (child.type == NodeType::LeafFug or child.type == NodeType::CentralDecidedFug) {
					if (child.score.lowerBound == 1) {
						anyWin = true;
					}
					if (child.score.upperBound != 0) {
						allLose = false;
					}
				} else {
					allLose = false;
				}
			} else {
				allLose = false;
			}
		}
		if (score.tries == 0) {
			score.winprob = smallWinProbability;
		} else {
			const float div{ static_cast<float>(score.tries + smallVisits) };
			score.winprob = score.tries / div * score.winprob + smallVisits / div * smallWinProbability;
		}
		score.tries += smallVisits;

		//finally, we set out upper and lower bounds
		if (type != NodeType::CentralDecidedAlt) {
			if (anyWin or allLose) {
				type = NodeType::CentralDecidedAlt;
				if (anyWin) {
					score.winprob = 0;
					score.upperBound = 0;
					score.lowerBound = 0;
				}
				if (allLose) {
					score.winprob = 1;
					score.upperBound = 1;
					score.lowerBound = 1;
				}
			} else {
				auto [ub, lb] = calc_bounds(static_cast<float>(score.tries), score.winprob);
				score.upperBound = std::max(ub, score.winprob);
				score.lowerBound = std::min(lb, score.winprob);
			}
		}
	}

	//signal all parents to update as well
	for (const std::size_t parent : parentIndices) {
		st.node_at(parent).update_det(st);
	}
}

std::size_t TreeNode::pick_child(SearchTree& st, std::size_t myIndex) const {
	NodeIteratorHelper helper{ st, myIndex, childrenIndices, childExists };
	return std::distance(helper.begin(), std::max_element(helper.begin(), helper.end()));
}

std::size_t TreeNode::select_child(const SearchTree& st, BestMoveSelectionPolicy policy) const {
	const TreeNode& firstChild{ st.node_at(childrenIndices.front()) };
	std::size_t bestChildIndex{ childrenIndices.front() };
	float bestChildChooseScore{ firstChild.get_choose_score() };
	float bestChildLowerBound{ firstChild.get_lower_bound() };
	float bestChildUpperBound{ firstChild.get_upper_bound() };
	float bestChildWinRate{ firstChild.get_win_rate() };
	std::size_t bestChildExplorations{ firstChild.get_explorations() };
	for (auto childIndexIter{ childrenIndices.begin() + 1 }; childIndexIter != childrenIndices.end(); ++childIndexIter) {
		const std::size_t childIndex{ *childIndexIter };
		const TreeNode& child{ st.node_at(childIndex) };
		switch (policy) {
		case BestMoveSelectionPolicy::HighestChooseScore:
			if (child.get_choose_score() > bestChildChooseScore) {
				bestChildIndex = childIndex;
				bestChildChooseScore = child.get_choose_score();
			}
			break;
		case BestMoveSelectionPolicy::HighestLowerBound:
			if (child.get_lower_bound() > bestChildLowerBound) {
				bestChildIndex = childIndex;
				bestChildLowerBound = child.get_lower_bound();
			}
			break;
		case BestMoveSelectionPolicy::HighestUpperBound:
			if (child.get_upper_bound() > bestChildUpperBound) {
				bestChildIndex = childIndex;
				bestChildUpperBound = child.get_upper_bound();
			}
			break;
		case BestMoveSelectionPolicy::HighestWinRate:
			if (child.get_win_rate() > bestChildWinRate) {
				bestChildIndex = childIndex;
				bestChildWinRate = child.get_win_rate();
			}
			break;
		case BestMoveSelectionPolicy::MostExplored:
			if (child.get_explorations() > bestChildExplorations) {
				bestChildIndex = childIndex;
				bestChildExplorations = child.get_explorations();
			}
			break;
		default:
			Exceptions::unimplemented();
		}
	}
	return bestChildIndex;
}

void TreeNode::print_info(const SearchTree& st, std::size_t myIndex, BestMoveSelectionPolicy policy, Move lastMove, std::uint8_t lastAlt) const {
	std::ignore = myIndex;

	print_own_info(false, lastMove, lastAlt);
	if (not (type == NodeType::CentralFug or type == NodeType::CentralDet or
		type == NodeType::CentralAlt or type == NodeType::RootFug or
		type == NodeType::RootDet or type == NodeType::CentralDecidedFug or
		type == NodeType::CentralDecidedDet or type == NodeType::CentralDecidedAlt)) {
		return;
	}
	if (score.tries < childrenIndices.size()) {
		return;
	}
	if (score.tries < 1) {
		return;
	}
	std::vector<std::size_t>::const_iterator chosenChild{};
	{
		std::vector<ChildInfo> childInfos{};
		for (std::vector<std::size_t>::const_iterator childIndexIter{ childrenIndices.begin() }; childIndexIter < childrenIndices.end(); ++childIndexIter) {
			if (childExists.at(childIndexIter - childrenIndices.begin())) {
				const std::size_t childIndex{ *childIndexIter };
				const TreeNode& child{ st.node_at(childIndex) };
				childInfos.emplace_back(childIndexIter, childIndex, child.get_choose_score(), child.get_lower_bound(), child.get_upper_bound(), child.get_win_rate(), child.get_explorations());
			}
		}
		if (childInfos.empty()) {
			return;
		}
		std::stable_sort(childInfos.begin(), childInfos.end(), [&] (const ChildInfo& l, const ChildInfo& r) {
			switch (policy) {
			case BestMoveSelectionPolicy::HighestChooseScore:
				return l.chooseScore > r.chooseScore;
			case BestMoveSelectionPolicy::HighestLowerBound:
				return l.lowerBound > r.lowerBound;
			case BestMoveSelectionPolicy::HighestUpperBound:
				return l.upperBound > r.upperBound;
			case BestMoveSelectionPolicy::HighestWinRate:
				return l.winRate > r.winRate;
			case BestMoveSelectionPolicy::MostExplored:
				return l.explorations > r.explorations;
			default:
				Exceptions::unimplemented();
			}
		});
		chosenChild = childInfos.front().iter;
		std::size_t number{ 0 };
		for (const ChildInfo& ci : childInfos) {
			st.node_at(ci.index).print_own_info(true,
												not possibleMoves.empty() ? possibleMoves.at(ci.iter - childrenIndices.begin()) : Move{ Move::NoneTag{} },
												not possibleAltPos.empty() ? possibleAltPos.at(ci.iter - childrenIndices.begin()) : 0ui8);
			if (++number >= 5) {
				break;
			}
		}
	}
	st.node_at(*chosenChild).print_info(st, *chosenChild, policy,
										not possibleMoves.empty() ? possibleMoves.at(chosenChild - childrenIndices.begin()) : Move{ Move::NoneTag{} },
										not possibleAltPos.empty() ? possibleAltPos.at(chosenChild - childrenIndices.begin()) : 0ui8);
}

void TreeNode::print_own_info(bool leadingTab, Move lastMove, std::uint8_t lastAlt) const {
	if (leadingTab && score.tries == 0) {
		return;
	}
	std::cout << "info ";
	if (leadingTab) {
		std::cout << '\t';
	}
	switch (type) {
	case NodeType::None:
		std::cout << "none ";
		break;
	case NodeType::RootFug:
	case NodeType::RootDet:
		std::cout << "root ";
		break;
	case NodeType::UnexploredAlt:
	case NodeType::UnexploredDet:
		std::cout << "unexplored " << lastMove << ' ';
		break;
	case NodeType::UnexploredFug:
		std::cout << "unexplored " << +lastAlt << ' ';
		break;
	case NodeType::CentralAlt:
	case NodeType::CentralDet:
		std::cout << "central " << lastMove << ' ';
		break;
	case NodeType::CentralFug:
		std::cout << "central " << +lastAlt << ' ';
		break;
	case NodeType::PreExpandAlt:
	case NodeType::PreExpandDet:
		std::cout << "preexpand " << lastMove << ' ';
		break;
	case NodeType::PreExpandFug:
		std::cout << "preexpand " << +lastAlt << ' ';
		break;
	case NodeType::LeafAlt:
	case NodeType::LeafDet:
		std::cout << "leaf " << lastMove << ' ';
		break;
	case NodeType::LeafFug:
		std::cout << "leaf " << +lastAlt << ' ';
		break;
	case NodeType::CentralDecidedAlt:
	case NodeType::CentralDecidedDet:
		std::cout << "decided " << lastMove << ' ';
		break;
	case NodeType::CentralDecidedFug:
		std::cout << "decided " << +lastAlt << ' ';
		break;
	default:
		std::cout << "unknown ";
		break;
	}
	if (score.tries > 0) {
		std::cout << score.tries << ' '
			<< get_choose_score() << ' '
			<< score.upperBound << ' '
			<< score.lowerBound << ' '
			<< get_win_rate();
	}
	std::cout << '\n';
}

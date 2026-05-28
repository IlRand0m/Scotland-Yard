#include "pch.h"
#include "SearchTree.h"

#include <cstdint>

#include <iostream>
#include <ostream>
#include <span>
#include <utility>
#include <vector>

#include "BestMoveSelectionPolicy.h"
#include "Deque.h"
#include "Evaluation.h"
#include "Move.h"
#include "NodeType.h"
#include "Position.h"
#include "TreeNode.h"


SearchTree::SearchTree(const Position& rootPos, std::span<const Move> rootMoves)
	: eval{ board }, aux{}, nodes{}, rootPos{rootPos}
{
	if (rootPos.is_tf()) {
		posMappingFug.insert(std::make_pair(std::hash<Position>{}(rootPos), std::size_t{ 0 }));
		nodes.emplace_back(rootPos, NodeType::RootFug).root_setup(*this, 0, rootMoves);
	} else {
		posMappingDet.insert(std::make_pair(std::hash<Position>{}(rootPos), std::size_t{ 0 }));
		nodes.emplace_back(rootPos, NodeType::RootDet).root_setup(*this, 0, rootMoves);
	}
}

void SearchTree::single_explore() {
	nodes.front().explore(*this, 0);
}

Move SearchTree::get_best_move(BestMoveSelectionPolicy policy) const {
	return nodes.front().get_best_move(*this, 0, policy);
}

void SearchTree::pv(std::uint64_t samples, BestMoveSelectionPolicy policy) const {
	std::cout << "info samples "
		<< samples
		<< " nodes "
		<< nodes.front().score.tries
		<< ' ' << policy << " pv";
	nodes.front().pv(*this, policy);
	std::cout << std::endl;
}

TreeNode& SearchTree::node_at(std::size_t index) {
	return nodes.at(index);
}

const TreeNode& SearchTree::node_at(std::size_t index) const {
	return nodes.at(index);
}

std::vector<std::size_t> SearchTree::map_children_fug(std::size_t parent, const Position& oldPos, std::span<const Move> moves, NodeType newNodeType) {
	std::vector<std::size_t> result{};
	for (std::size_t i{ 0 }; i < moves.size(); ++i) {
		result.emplace_back(map_child_fug(parent, oldPos, moves[i], newNodeType));
	}
	return result;
}

std::vector<std::size_t> SearchTree::map_children_det(std::size_t parent, const Position& oldPos, std::span<const Move> moves, NodeType newNodeType) {
	std::vector<std::size_t> result{};
	for (std::size_t i{ 0 }; i < moves.size(); ++i) {
		result.emplace_back(map_child_det(parent, oldPos, moves[i], newNodeType));
	}
	return result;
}

std::vector<std::size_t> SearchTree::map_children_alt(std::size_t parent, const Position& oldPos, std::span<const std::uint8_t> altPositions, NodeType newNodeType) {
	std::vector<std::size_t> result{};
	for (std::size_t i{ 0 }; i < altPositions.size(); ++i) {
		result.emplace_back(map_child_alt(parent, oldPos, altPositions[i], newNodeType));
	}
	return result;
}

std::size_t SearchTree::map_child_fug(std::size_t parent, const Position& oldPos, Move move, NodeType newNodeType) {
	const Position curPos{ oldPos.do_move(move) };
	const std::size_t curHash{ std::hash<Position>{}(curPos) };
	auto [beg, end] = posMappingFug.equal_range(curHash);
	for (auto iter{ beg }; iter != end; ++iter) {
		const std::size_t potentialMatch{ iter->second };
		if (nodes.at(potentialMatch).curPos == curPos) {
			//match found!
			//tell that node
			nodes.at(potentialMatch).add_parent(parent);
			return potentialMatch;
		}
	}
	//no match found, create new node
	const std::size_t newIndex{ nodes.size() };
	posMappingFug.insert(std::make_pair(curHash, newIndex));
	nodes.emplace_back(curPos, newNodeType, parent);
	return newIndex;
}

std::size_t SearchTree::map_child_det(std::size_t parent, const Position& oldPos, Move move, NodeType newNodeType) {
	const Position curPos{ oldPos.do_move(move) };
	const std::size_t curHash{ std::hash<Position>{}(curPos) };
	auto [beg, end] = posMappingDet.equal_range(curHash);
	for (auto iter{ beg }; iter != end; ++iter) {
		const std::size_t potentialMatch{ iter->second };
		if (nodes.at(potentialMatch).curPos == curPos) {
			//match found!
			//tell that node
			nodes.at(potentialMatch).add_parent(parent);
			return potentialMatch;
		}
	}
	//no match found, create new node
	const std::size_t newIndex{ nodes.size() };
	posMappingDet.insert(std::make_pair(curHash, newIndex));
	nodes.emplace_back(curPos, newNodeType, parent);
	return newIndex;
}

std::size_t SearchTree::map_child_alt(std::size_t parent, const Position& oldPos, std::uint8_t altPosition, NodeType newNodeType) {
	Position curPos{ oldPos };
	curPos.clear_alt_pos();
	curPos.assume_f_pos(altPosition);
	const std::size_t curHash{ std::hash<Position>{}(curPos) };
	auto [beg, end] = posMappingAlt.equal_range(curHash);
	for (auto iter{ beg }; iter != end; ++iter) {
		const std::size_t potentialMatch{ iter->second };
		if (nodes.at(potentialMatch).curPos == curPos) {
			//match found!
			//tell that node
			nodes.at(potentialMatch).add_parent(parent);
			return potentialMatch;
		}
	}
	//no match found, create new node
	const std::size_t newIndex{ nodes.size() };
	posMappingAlt.insert(std::make_pair(curHash, newIndex));
	nodes.emplace_back(curPos, newNodeType, parent);
	return newIndex;
}

Evaluation& SearchTree::get_eval() {
	return eval;
}

EvaluationAuxiliary& SearchTree::get_aux() {
	return aux;
}

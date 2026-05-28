#pragma once
#include <cstdint>

#include <random>
#include <span>
#include <unordered_map>
#include <vector>

#include "Board.h"
#include "Deque.h"
#include "Evaluation.h"
#include "Position.h"
#include "TreeNode.h"


enum class BestMoveSelectionPolicy;
enum class NodeType;

class Move;


class SearchTree {
public:
	SearchTree(const Position& rootPos, std::span<const Move> rootMoves);

	void single_explore();

	Move get_best_move(BestMoveSelectionPolicy policy) const;
	void pv(std::uint64_t samples, BestMoveSelectionPolicy policy) const;

	TreeNode& node_at(std::size_t index);
	const TreeNode& node_at(std::size_t index) const;

	std::vector<std::size_t> map_children_fug(std::size_t parent, const Position& oldPos, std::span<const Move> moves, NodeType newNodeType);
	std::vector<std::size_t> map_children_det(std::size_t parent, const Position& oldPos, std::span<const Move> moves, NodeType newNodeType);
	std::vector<std::size_t> map_children_alt(std::size_t parent, const Position& oldPos, std::span<const std::uint8_t> altPositions, NodeType newNodeType);
	std::size_t map_child_fug(std::size_t parent, const Position& oldPos, Move move, NodeType newNodeType);
	std::size_t map_child_det(std::size_t parent, const Position& oldPos, Move move, NodeType newNodeType);
	std::size_t map_child_alt(std::size_t parent, const Position& oldPos, std::uint8_t altPosition, NodeType newNodeType);

	Evaluation& get_eval();
	EvaluationAuxiliary& get_aux();

private:
	Board board;
	Evaluation eval;
	EvaluationAuxiliary aux;
	Deque<TreeNode> nodes;
	std::unordered_multimap<std::size_t, std::size_t> posMappingFug;
	std::unordered_multimap<std::size_t, std::size_t> posMappingDet;
	std::unordered_multimap<std::size_t, std::size_t> posMappingAlt;
	Position rootPos;
};

#pragma once
#include <cstdint>

#include <vector>

#include <gsl/span>

#include "Move.h"
#include "NodeType.h"
#include "Position.h"


enum class BestMoveSelectionPolicy;

class SearchTree;
class NodeIteratorHelper;
class NodeIterator;


class TreeNode {
public:
	friend class SearchTree;
	friend class NodeIteratorHelper;
	friend class NodeIterator;

	struct NodeScore {
	public:
		unsigned tries = 0;
		float winprob = 0;
		float upperBound = 1;
		float lowerBound = 0;
	};

	TreeNode(const Position& pos, NodeType type);

	TreeNode(const Position& pos, NodeType type, std::size_t myParent);

	void root_setup(SearchTree& st, std::size_t myIndex, gsl::span<const Move> moves);
	void explore(SearchTree& st, std::size_t myIndex);

	void add_parent(std::size_t parentIndex);

	Move get_best_move(const SearchTree& st, std::size_t myIndex, BestMoveSelectionPolicy policy) const;
	void pv(const SearchTree& st, BestMoveSelectionPolicy policy) const;

private:
	float get_choose_score() const;
	float get_lower_bound() const;
	float get_upper_bound() const;
	float get_win_rate() const;
	std::size_t get_explorations() const;

	void explore_child_fug(SearchTree& st, std::size_t myIndex);
	void explore_child_det(SearchTree& st, std::size_t myIndex);
	void explore_child_alt(SearchTree& st, std::size_t myIndex);

	void initial_explore_fug();
	void initial_explore_det();
	void initial_explore_alt();

	void explore_leaf_fug(SearchTree& st);
	void explore_leaf_det(SearchTree& st);
	void explore_leaf_alt(SearchTree& st);

	void explore_preexpand_fug(SearchTree& st);
	void explore_preexpand_det(SearchTree& st);
	void explore_preexpand_alt(SearchTree& st);

	void explore_central_fug(SearchTree& st, std::size_t myIndex);
	void explore_central_det(SearchTree& st, std::size_t myIndex);
	void explore_central_alt(SearchTree& st, std::size_t myIndex);

	void update_fug(SearchTree& st);
	void update_det(SearchTree& st);
	void update_alt(SearchTree& st);

	std::size_t pick_child(SearchTree& st, std::size_t myIndex) const;
	std::size_t select_child(const SearchTree& st, BestMoveSelectionPolicy policy) const;
	void print_info(const SearchTree& st, std::size_t myIndex, BestMoveSelectionPolicy policy, Move lastMove, std::uint8_t lastAlt) const;
	void print_own_info(bool leadingTab, Move lastMove, std::uint8_t lastAlt) const;

	std::vector<std::size_t> childrenIndices;
	std::vector<std::size_t> parentIndices;
	std::vector<Move> possibleMoves;
	std::vector<std::uint8_t> possibleAltPos;
	std::vector<bool> childExists;
	NodeScore score = {};
	NodeType type = NodeType::None;
	Position curPos = {};
	bool isLeafWin = false;
	std::uint8_t smallVisits = 0;
	float smallWinProbability = 0;
};

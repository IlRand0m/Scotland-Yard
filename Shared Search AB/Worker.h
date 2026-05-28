#pragma once
#include <cstdint>

#include <array>
#include <atomic>
#include <memory>

#include "ButterflyHistory.h"
#include "ContinuationHistory.h"
#include "CounterMoveHistory.h"
#include "Depth.h"
#include "Evaluation.h"
#include "LowPlyHistory.h"
#include "Position.h"
#include "RootMove.h"
#include "SearchLimits.h"
#include "SearchStack.h"
#include "TimeTypes.h"


enum class NodeType;

class OptionsMap;
class ThreadPool;
class TranspositionTable;
class Value;
class Engine;


namespace Search {
	class SharedState;
	class ISearchManager;
	class SearchManager;

	class Worker {
	public:
		Worker(SharedState& sharedState, std::unique_ptr<ISearchManager> sm, std::size_t threadId);

		// Called at instantiation to initialize reductions tables.
		// Reset histories, usually before a new game.
		void clear();

		// Called when the program receives the UCI 'go' command.
		// It searches from the root position and outputs the "bestmove".
		void start_searching();

		bool is_mainthread() const;

		// Public because they need to be updatable by the stats
		ButterflyHistory mainHistory;
		LowPlyHistory lowPlyHistory;

		CounterMoveHistory counterMoveHistory;
		ContinuationHistory continuationHistory;

		friend class ::Engine;

	private:
		void iterative_deepening();

		// This is the main search function, for both PV and non-PV nodes
		template <bool IsTF, NodeType nodeType>
		Value search(const Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth, bool cutNode);

		// Quiescence search function, which is called by the main search
		template <bool IsTF, NodeType nodeType>
		Value qsearch(const Position& pos, Search::StackIter ss, Value alpha, Value beta);

		// search root
		template <NodeType nodeType>
		Value search_root(const Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth);

		//internal search dispatch to deal with det turn better
		template <bool IsTF, NodeType currentNodeType, NodeType nextNodeType>
		Value search_internal_dispatch(Position& pos, Search::StackIter ss, Value alpha, Value beta, Depth depth, bool cutNode);
		template <bool IsTF, NodeType currentNodeType, NodeType nextNodeType>
		Value qsearch_internal_dispatch(Position& pos, Search::StackIter ss, Value alpha, Value beta);

		Depth reduction_at(std::size_t idx) const;
		Depth reduction(bool i, Depth d, int mn, std::int64_t delta) const;

		// Pointer to the search manager, only allowed to be called by the main thread
		SearchManager* main_manager() const;

		Duration elapsed_time() const;

		Search::Limits limits;

		std::size_t pvIdx;
		std::size_t pvLast;
		std::atomic_uint64_t nodes;
		std::atomic_uint64_t bestMoveChanges;
		int selDepth;
		int nmpMinPly;

		Position rootPos;
		RootMoves rootMoves;
		Depth rootDepth;
		Depth completedDepth;
		std::int64_t rootDelta;

		std::size_t threadIdx;

		// Reductions lookup table initialized at startup
		std::array<int, 50> reductions;  // [depth or moveNumber]

		// The main thread has a SearchManager, the others have a NullSearchManager
		std::unique_ptr<ISearchManager> manager;

		EvaluationAuxiliary evalAux;
		Evaluation& eval;
		const OptionsMap& options;
		ThreadPool& threads;
		TranspositionTable& tt;

		friend class ::ThreadPool;
		friend class SearchManager;
	};
}

#pragma once
class Evaluation;
class OptionsMap;
class ThreadPool;
class TranspositionTable;

namespace Search {
	class SharedState {
	public:
		Evaluation& eval;
		const OptionsMap& options;
		ThreadPool& threads;
		TranspositionTable& tt;
	};
}

#pragma once
#include <functional>
#include <string_view>

#include "ISearchManager.h"
#include "TimeManagement.h"


class Depth;
class ThreadPool;
class TranspositionTable;


namespace Search {
	struct InfoShort;
	struct InfoFull;
	struct InfoIteration;
	class Worker;

	class SearchManager final : public ISearchManager {
	public:
		using UpdateShort = std::function<void(const InfoShort&)>;
		using UpdateFull = std::function<void(const InfoFull&)>;
		using UpdateIter = std::function<void(const InfoIteration&)>;
		using UpdateBestmove = std::function<void(std::string_view, std::string_view)>;

		struct UpdateContext {
			UpdateShort    onUpdateNoMoves;
			UpdateFull     onUpdateFull;
			UpdateIter     onIter;
			UpdateBestmove onBestmove;
		};


		SearchManager(const UpdateContext& updateContext) noexcept;

		void check_time(Search::Worker& worker) override;

		void pv(Search::Worker& worker,
				const ThreadPool& threads,
				const TranspositionTable& tt,
				Depth depth);

		void trace();

		TimeManagement tm;
		double originalTimeAdjust;
		int callsCnt;
		std::size_t id;

		const UpdateContext& updates;
	};
}

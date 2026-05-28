#include "pch.h"

#include "SearchManager.h"

#include <cstdint>

#include <algorithm>
#include <functional>
#include <ostream>
#include <sstream>
#include <string>

#include <SyncIostream.h>
#include "Depth.h"
#include "Info.h"
#include "Move.h"
#include "OptionName.h"
#include "OptionsMap.h"
#include "RootMove.h"
#include "SYIEngine.h"
#include "ThreadPool.h"
#include "TimeTypes.h"
#include "Tracing.h"
#include "TranspositionTable.h"
#include "Value.h"
#include "Worker.h"


namespace Search {
	SearchManager::SearchManager(const UpdateContext& updateContext) noexcept :
		tm{},
		originalTimeAdjust{},
		callsCnt{ 0 },
		id{ 0 },
		updates{ updateContext } {}

	void SearchManager::check_time(Search::Worker& worker) {
		if (--callsCnt > 0)
			return;

		// When using nodes, ensure checking rate is not lower than 0.1% of nodes
		callsCnt = worker.limits.m_nodes ? std::min(512, int(worker.limits.m_nodes / 1024)) : 512;

		const Duration elapsed{ tm.elapsed_time() };

		if (// Later we rely on the fact that we can at least use the mainthread previous
			// root-search score and PV in a multithreaded environment to prove mated-in scores.
			worker.completedDepth >= 1
			and ((worker.limits.use_time_management() and elapsed > tm.maximum())
				or (worker.limits.m_nodes && worker.threads.nodes_searched() >= worker.limits.m_nodes))
			) {
			worker.threads.set_search_aborted();
			worker.threads.set_stopflag();
		}
	}

	void SearchManager::pv(Search::Worker& worker,
						   const ThreadPool& threads,
						   const TranspositionTable& tt,
						   Depth depth)
	{
		const std::uint64_t nodes{ threads.nodes_searched() };
		const Search::RootMoves& rootMoves{ worker.rootMoves };
		//const Position& pos{ worker.rootPos };
		const std::size_t pvIdx{ worker.pvIdx };
		const std::size_t multiPV{ std::min(static_cast<std::size_t>(static_cast<std::int64_t>(worker.options[OptionName::MultiPV])), rootMoves.size()) };

		for (std::size_t i{ 0 }; i < multiPV; ++i) {
			const bool updated{ rootMoves.at(i).value() != -Values::Infinite };

			if (depth == 1 && !updated && i > 0)
				continue;

			const Depth d{ updated ? depth : std::max(Depth{ 1 }, depth - Depth{ 1 }) };
			Value v{ updated ? rootMoves.at(i).syi_value() : rootMoves.at(i).prevValue()};

			if (v == -Values::Infinite)
				v = Values::Zero;

			const bool isExact{ i != pvIdx or !updated };  // tablebase- and previous-scores are exact

			std::stringstream pv{};

			for (const Move& m : rootMoves.at(i).pv())
				pv << m << ' ';

			std::string pvStr{ pv.str() };

			// Remove last whitespace
			if (!pvStr.empty())
				pvStr.pop_back();

			const std::string wl{ worker.options[OptionName::ShowWL] ? SYIEngine::to_wl(v) : "" };
			const std::string bound = rootMoves[i].is_lowerBound() ? "lowerbound" : (rootMoves[i].is_upperBound() ? "upperbound" : "");

			InfoFull info{};

			info.depth = d;
			info.selDepth = rootMoves[i].selDepth();
			info.multiPV = i + 1;
			info.score = { v };
			info.wl = wl;

			if (!isExact)
				info.bound = bound;

			const std::int64_t time{ tm.elapsed_time().count() + 1 };
			info.timeMs = static_cast<std::size_t>(time);
			info.nodes = static_cast<std::size_t>(nodes);
			info.nps = static_cast<std::size_t>(nodes * 1000 / time);
			info.pv = pvStr;
			info.hashfull = tt.hashfull();

			updates.onUpdateFull(info);
		}
	}

	void SearchManager::trace() {
		std::stringstream ss{};

		Tracing::write(ss);

		sync_cout << ss.str();
	}
}

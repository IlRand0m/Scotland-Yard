#pragma once

namespace Search {
	class Worker;

	class ISearchManager {
	public:
		virtual ~ISearchManager() noexcept {}
		virtual void check_time(Search::Worker&) = 0;
	};
}

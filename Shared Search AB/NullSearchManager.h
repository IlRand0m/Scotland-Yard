#pragma once
#include "ISearchManager.h"


namespace Search {
	class NullSearchManager final : public ISearchManager {
	public:
		void check_time(Search::Worker& worker) noexcept override;
	};
}

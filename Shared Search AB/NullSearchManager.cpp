#include "pch.h"

#include "NullSearchManager.h"


namespace Search {
	class Worker;

	void NullSearchManager::check_time(Search::Worker&) noexcept {}
}

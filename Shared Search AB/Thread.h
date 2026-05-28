#pragma once
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

#include "ISearchManager.h"
#include "SharedState.h"


namespace Search {
	class Worker;
}


class Thread {
public:
	static inline constexpr int LogVerbosityLevel = 2;

	Thread(Search::SharedState& sharedState, std::unique_ptr<Search::ISearchManager> manager, std::size_t id);
	~Thread() noexcept(false);

	void idle_loop();
	void start_searching();
	void clear_worker();
	void run_custom_job(std::function<void()> f);

	void wait_for_search_finished();
	std::size_t id() const;

	std::unique_ptr<Search::Worker> worker;
	std::function<void()> jobFunc;

private:
	std::mutex mutex;
	std::condition_variable cv;
	std::size_t idx;
	bool exit = false;
	bool searching = true;
	std::thread thread;
};

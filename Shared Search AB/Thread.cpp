#include "pch.h"

#if !defined(SEARCH_BNS) && !defined(SEARCH_AB)
#error "Search type was not defined"
#endif

#include "Thread.h"

#include <cstdlib>

#include <chrono>
#include <mutex>
#include <thread>
#include <memory>
#include <functional>
#include <exception>
#include <ostream>
#include <utility>

#include "ConditionCheck.h"
#include "SharedState.h"
#include "ISearchManager.h"
#include "Worker.h"
#include "SyncIostream.h"


Thread::~Thread() noexcept(false) {
	check(not searching, __FILE__, __LINE__);

	exit = true;
	start_searching();
	thread.join();
}

Thread::Thread(Search::SharedState& sharedState, std::unique_ptr<Search::ISearchManager> manager, std::size_t id) :
	idx(id),
	thread(&Thread::idle_loop, this)
{
	wait_for_search_finished();

	run_custom_job([this, &sharedState, &manager, id] () {
		this->worker = std::make_unique<Search::Worker>(sharedState, std::move(manager), id);
	});

	wait_for_search_finished();
}

void Thread::start_searching() {
	check(worker != nullptr, __FILE__, __LINE__);
	run_custom_job([this] () { worker->start_searching(); });
}

void Thread::clear_worker() {
	check(worker != nullptr, __FILE__, __LINE__);
	run_custom_job([this] () { worker->clear(); });
}

void Thread::run_custom_job(std::function<void()> f) {
	{
		std::unique_lock<std::mutex> lk{ mutex };
		cv.wait(lk, [&] { return !searching; });
		jobFunc = std::move(f);
		searching = true;
	}
	cv.notify_one();
}

void Thread::idle_loop() try {
	while (true) {
		std::unique_lock<std::mutex> lk{ mutex };
		searching = false;
		cv.notify_one();  // Wake up anyone waiting for search finished
		cv.wait(lk, [&] { return searching; });

		if (exit)
			return;

		std::function<void()> job = std::move(jobFunc);
		jobFunc = nullptr;

		lk.unlock();

		if (job)
			job();
	}
} catch (const std::exception& e) {
	sync_cout << "\n\nException in Thread:\n"
		<< e.what()
		<< std::endl;
	std::exit(EXIT_FAILURE);
} catch (...) {
	sync_cout << "\n\nNon-std::exception in Thread" << std::endl;
	std::exit(EXIT_FAILURE);
}

void Thread::wait_for_search_finished() {
	std::unique_lock<std::mutex> lk{ mutex };
	cv.wait(lk, [&] { return !searching; });
}

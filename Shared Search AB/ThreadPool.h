#pragma once
#include <cstdint>

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

#include "SearchManager.h"


class Position;
class SearchLimits;
class Thread;
namespace Search {
	class Limits;
	class SharedState;
	class Worker;
}


class ThreadPool {
public:
	ThreadPool() noexcept;
	ThreadPool(const ThreadPool&) = delete;
	ThreadPool(ThreadPool&&) = delete;
	ThreadPool& operator=(const ThreadPool&) = delete;
	ThreadPool& operator=(ThreadPool&&) = delete;
	~ThreadPool() noexcept(false);

	void start_thinking(const Position& pos, const Search::Limits& limits);
	void run_on_thread(std::size_t threadId, std::function<void()> f);
	void wait_on_thread(std::size_t threadId);
	std::size_t num_threads() const noexcept;
	void clear();
	void set(Search::SharedState sharedState, const Search::SearchManager::UpdateContext& updateContext);

	Search::SearchManager* main_manager();
	Thread* main_thread() const noexcept;
	std::uint64_t nodes_searched() const;
	Thread* get_best_thread() const;
	void start_searching();
	void wait_for_search_finished() const;

	void set_stopflag() noexcept;
	bool is_stopflag_set() const noexcept;

	bool should_increase_depth() const noexcept;

	void set_search_aborted() noexcept;
	bool is_search_aborted() const noexcept;

	std::vector<std::unique_ptr<Thread>>::const_iterator begin() const noexcept;
	std::vector<std::unique_ptr<Thread>>::const_iterator end() const noexcept;

	std::size_t size() const noexcept;
	bool empty() const noexcept;

private:
	std::uint64_t accumulate(std::atomic<std::uint64_t> Search::Worker::* member) const;

	std::vector<std::unique_ptr<Thread>> threads;

	std::atomic_bool stop;
	std::atomic_bool abortedSearch;
	std::atomic_bool increaseDepth;
};

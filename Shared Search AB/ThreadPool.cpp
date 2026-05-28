#include "pch.h"

#include "ThreadPool.h"

#include <cstdint>

#include <atomic>
#include <functional>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

#include "ISearchManager.h"
#include "Move.h"
#include "MoveGen.h"
#include "NullSearchManager.h"
#include "OptionName.h"
#include "OptionsMap.h"
#include "Position.h"
#include "RootMove.h"
#include "SearchManager.h"
#include "SharedState.h"
#include "Thread.h"
#include "Value.h"
#include "Worker.h"


ThreadPool::ThreadPool() noexcept = default;
ThreadPool::~ThreadPool() noexcept(false) {
	// destroy any existing thread(s)
	if (not threads.empty()) {
		main_thread()->wait_for_search_finished();

		threads.clear();
	}
}

void ThreadPool::start_thinking(const Position& pos, const Search::Limits& limits) {
	main_thread()->wait_for_search_finished();

	stop = abortedSearch = false;

	increaseDepth = true;

	Search::RootMoves rootMoves;
	const std::vector<Move> legalmoves{ MoveGen::moves(pos) };

	if (rootMoves.empty())
		for (const Move& m : legalmoves)
			rootMoves.emplace_back(m);

	// We use Position::set() to set root position across threads. But there are
	// some StateInfo fields (previous, pliesFromNull, capturedPiece) that cannot
	// be deduced from a fen string, so set() clears them and they are set from
	// setupStates->back() later. The rootState is per thread, earlier states are
	// shared since they are read-only.
	for (std::unique_ptr<Thread>& th : threads) {
		th->run_custom_job([&] () {
			th->worker->limits = limits;
			th->worker->nodes = th->worker->bestMoveChanges = th->worker->nmpMinPly = 0;
			th->worker->rootDepth = th->worker->completedDepth = 0;
			th->worker->rootMoves = rootMoves;
			th->worker->rootPos = pos;
		});
	}

	for (auto&& th : threads)
		th->wait_for_search_finished();

	main_thread()->start_searching();
}

void ThreadPool::run_on_thread(std::size_t threadId, std::function<void()> f) {
	threads.at(threadId)->run_custom_job(std::move(f));
}

void ThreadPool::wait_on_thread(std::size_t threadId) {
	threads.at(threadId)->wait_for_search_finished();
}

std::size_t ThreadPool::num_threads() const noexcept {
	return threads.size();
}

void ThreadPool::clear() {
	if (threads.empty())
		return;

	for (std::unique_ptr<Thread>& th : threads)
		th->clear_worker();

	for (std::unique_ptr<Thread>& th : threads)
		th->wait_for_search_finished();

	main_manager()->callsCnt = 0;
}

void ThreadPool::set(Search::SharedState sharedState, const Search::SearchManager::UpdateContext& updateContext) {
	if (not threads.empty()) {
		main_thread()->wait_for_search_finished();

		threads.clear();
	}

	const std::size_t requested{ static_cast<std::size_t>(static_cast<std::int64_t>(sharedState.options[OptionName::Threads])) };

	if (requested > 0) {

		while (threads.size() < requested) {
			const std::size_t threadId = threads.size();
			std::unique_ptr<Search::ISearchManager> manager = threadId == 0 ? std::unique_ptr<Search::ISearchManager>(
				std::make_unique<Search::SearchManager>(updateContext))
				: std::make_unique<Search::NullSearchManager>();

			threads.emplace_back(std::make_unique<Thread>(sharedState, std::move(manager), threadId));
		}

		clear();

		main_thread()->wait_for_search_finished();
	}
}

Search::SearchManager* ThreadPool::main_manager() {
	return main_thread()->worker->main_manager();
}

Thread* ThreadPool::main_thread() const noexcept {
	return threads.front().get();
}

std::uint64_t ThreadPool::nodes_searched() const {
	return accumulate(&Search::Worker::nodes);
}

Thread* ThreadPool::get_best_thread() const {
	Thread* bestThread = threads.front().get();
	Value   minScore = Values::None;

	std::unordered_map<Move, std::int64_t> votes(2 * std::min(size(), bestThread->worker->rootMoves.size()));

	// Find the minimum score of all threads
	for (const std::unique_ptr<Thread>& th : threads)
		minScore = std::min(minScore, th->worker->rootMoves.front().value());

	// Vote according to score and depth, and select the best thread
	auto thread_voting_value = [minScore] (Thread* th) {
		return (th->worker->rootMoves.front().value() - minScore + 14) * int(th->worker->completedDepth);
	};

	for (const std::unique_ptr<Thread>& th : threads)
		votes[th->worker->rootMoves.front().pv().front()] += static_cast<std::int64_t>(thread_voting_value(th.get()));

	for (const std::unique_ptr<Thread>& th : threads) {
		const Value bestThreadScore = bestThread->worker->rootMoves.front().value();
		const Value newThreadScore = th->worker->rootMoves.front().value();

		const gsl::span bestThreadPV = bestThread->worker->rootMoves.front().pv();
		const gsl::span newThreadPV = th->worker->rootMoves.front().pv();

		const std::int64_t bestThreadMoveVote = votes[bestThreadPV.front()];
		const std::int64_t newThreadMoveVote = votes[newThreadPV.front()];

		const bool bestThreadInProvenWin = is_win(bestThreadScore);
		const bool newThreadInProvenWin = is_win(newThreadScore);

		const bool bestThreadInProvenLoss =
			bestThreadScore != -Values::Infinite && is_loss(bestThreadScore);
		const bool newThreadInProvenLoss =
			newThreadScore != -Values::Infinite && is_loss(newThreadScore);

		// We make sure not to pick a thread with truncated principal variation
		const bool betterVotingValue =
			thread_voting_value(th.get()) * int(newThreadPV.size() > 2)
		  > thread_voting_value(bestThread) * int(bestThreadPV.size() > 2);

		  if (bestThreadInProvenWin) {
			  // Make sure we pick the shortest mate / TB conversion
			  if (newThreadScore > bestThreadScore)
				  bestThread = th.get();
		  } else if (bestThreadInProvenLoss) {
			  // Make sure we pick the shortest mated / TB conversion
			  if (newThreadInProvenLoss && newThreadScore < bestThreadScore)
				  bestThread = th.get();
		  } else if (newThreadInProvenWin || newThreadInProvenLoss
					|| (!is_loss(newThreadScore)
					&& (newThreadMoveVote > bestThreadMoveVote
					|| (newThreadMoveVote == bestThreadMoveVote && betterVotingValue))))
			  bestThread = th.get();
	}

	return bestThread;
}

void ThreadPool::start_searching() {
	for (auto&& th : threads)
		if (th != threads.front())
			th->start_searching();
}

void ThreadPool::wait_for_search_finished() const {
	for (auto&& th : threads)
		if (th != threads.front())
			th->wait_for_search_finished();
}

void ThreadPool::set_stopflag() noexcept {
	stop.store(true, std::memory_order::release);
}

bool ThreadPool::is_stopflag_set() const noexcept {
	return stop.load(std::memory_order::acquire);
}

bool ThreadPool::should_increase_depth() const noexcept {
	return increaseDepth.load(std::memory_order::acquire);
}

void ThreadPool::set_search_aborted() noexcept {
	abortedSearch.store(true, std::memory_order::release);
}

bool ThreadPool::is_search_aborted() const noexcept {
	return abortedSearch.load(std::memory_order::acquire);
}

std::vector<std::unique_ptr<Thread>>::const_iterator ThreadPool::begin() const noexcept {
	return threads.begin();
}

std::vector<std::unique_ptr<Thread>>::const_iterator ThreadPool::end() const noexcept {
	return threads.end();
}

std::size_t ThreadPool::size() const noexcept {
	return threads.size();
}

bool ThreadPool::empty() const noexcept {
	return threads.empty();
}

std::uint64_t ThreadPool::accumulate(std::atomic_uint64_t Search::Worker::* member) const {

	std::uint64_t sum = 0;
	for (auto&& th : threads)
		sum += (th->worker.get()->*member).load(std::memory_order::relaxed);
	return sum;
}

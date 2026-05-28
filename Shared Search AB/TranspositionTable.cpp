#include "pch.h"

#include "TranspositionTable.h"

#include <cstdint>
#include <cstring>

#include <chrono>
#include <limits>
#include <memory>
#include <mutex>
#include <new>
#include <span>
#include <tuple>
#include <utility>

#include <gsl/span>

#include "ConditionCheck.h"
#include "Exceptions.h"
#include "Move.h"
#include "ProbeResult.h"
#include "TableData.h"
#include "TableEntry.h"
#include "TableGroup.h"
#include "TableKey.h"
#include "TableWriter.h"
#include "ThreadPool.h"
#include "util.h"


TranspositionTable::TranspositionTable() noexcept : 
#ifdef TT_STATIC
	ptr{ nullptr }, amountGroups{ 0 }, generation_{ 0 }
#endif
#ifdef TT_GROWING
	mutex{}, map{}
#endif
{}

#ifdef TT_STATIC
TranspositionTable::~TranspositionTable() noexcept {
	for (std::size_t i{ 0 }; i < amountGroups; ++i) {
		std::destroy_at(&ptr[i]);
	}

	::operator delete[](ptr.release());
}
#endif

#ifdef TT_GROWING
TranspositionTable::~TranspositionTable() noexcept = default;
#endif

// Sets the size of the transposition table,
// measured in megabytes. Transposition table consists
// of clusters and each cluster consists of ClusterSize number of TTEntry.
void TranspositionTable::resize(size_t mbSize, ThreadPool& threads) {
#ifdef TT_STATIC
	amountGroups = mbSize * 1024 * 1024 / sizeof(TableGroup);

	ptr = std::unique_ptr<TableGroup[]>(static_cast<TableGroup*>(::operator new[](sizeof(TableGroup) * amountGroups)));

	clear_after_resize(threads);
#endif
#ifdef TT_GROWING
	std::ignore = threads;
	map.clear();
	map.reserve(mbSize * 1024 * 1024 / sizeof(TableData));
#endif
}

// Initializes the entire transposition table to zero,
// in a multi-threaded way.
void TranspositionTable::clear(ThreadPool& threads) {
#ifdef TT_STATIC
	generation_ = 0;
	const std::size_t threadCount = threads.num_threads();

	for (std::size_t i = 0; i < threadCount; ++i) {
		threads.run_on_thread(i, [this, i, threadCount] () {
			// Each thread will zero its part of the hash table
			const std::size_t stride = amountGroups / threadCount;
			const std::size_t start = stride * i;
			const std::size_t len = i + 1 != threadCount ? stride : amountGroups - start;

			for (std::size_t idx{ start }, end{ start + len }; idx != end; ++idx) {
				ptr[idx].clear();
			}
		});
	}

	for (std::size_t i = 0; i < threadCount; ++i)
		threads.wait_on_thread(i);
#endif
#ifdef TT_GROWING
	std::ignore = threads;
	map.clear();
#endif
}

// Returns an approximation of the hashtable
// occupation during a search. The hash is x permill full, as per SYI protocol.
// Only counts entries which match the current generation.
int TranspositionTable::hashfull(int maxAge) const {
#ifdef TT_STATIC
	int cnt = 0;
	for (int i = 0; i < 1000; ++i)
		for(const TableEntry& entry : ptr[i])
			cnt += entry.is_used() and entry.relative_age(generation_) <= maxAge;

	return cnt / TableGroup::GroupSize;
#endif
#ifdef TT_GROWING
	std::ignore = maxAge;
	return static_cast<int>(1000 * map.load_factor() / map.max_load_factor());
#endif
}

void TranspositionTable::new_search() {
#ifdef TT_STATIC
	generation_ += 1;
#endif
}

std::uint8_t TranspositionTable::generation() const {
#ifdef TT_STATIC
	return generation_;
#endif
#ifdef TT_GROWING
	return 0;
#endif
}

// Looks up the current position in the transposition table.
ProbeResult TranspositionTable::probe(const Position& pos) const {
#ifdef TT_STATIC
	const TableKey key{ pos };
	const std::size_t hash{ std::hash<TableKey>{}(key) };
	const std::size_t groupIdx{ hash % amountGroups };
	return ptr[groupIdx].probe(key, muteces[groupIdx % muteces.size()]);
#endif
#ifdef TT_GROWING
	const TableKey key{ pos };
	std::shared_lock lock{ mutex };
	const auto iter{ map.find(key) };
	if (iter != map.end()) {
		return { iter->second.read(), TableWriter{ map, mutex } };
	}
	return { std::nullopt, TableWriter{ map, mutex } };
#endif
}

#ifdef TT_STATIC
TableGroup* TranspositionTable::first_entry(const Position& pos) const {
#endif
#ifdef TT_GROWING
TableEntry* TranspositionTable::first_entry(const Position & pos) const {
#endif
#ifdef TT_STATIC
	const TableKey key{ pos };
	const std::size_t hash{ std::hash<TableKey>{}(key) };
	const std::size_t groupIdx{ hash % amountGroups };
	return &ptr[groupIdx];
#endif
#ifdef TT_GROWING
	const TableKey key{ pos };
	std::shared_lock lock{ mutex };
	const auto iter{ map.find(key) };
	if (iter != map.end()) {
		return &iter->second;
	}
	return nullptr;
#endif
}

void TranspositionTable::prefetch(const Position& pos) const {
	util::prefetch<Hint::T0>(first_entry(pos));
}

void TranspositionTable::clear_after_resize(ThreadPool& threads) {
#ifdef TT_STATIC
	generation_ = 0;
	const std::size_t threadCount = threads.num_threads();

	for (std::size_t i = 0; i < threadCount; ++i) {
		threads.run_on_thread(i, [this, i, threadCount] () {
			// Each thread will zero its part of the hash table
			const std::size_t stride = amountGroups / threadCount;
			const std::size_t start = stride * i;
			const std::size_t len = i + 1 != threadCount ? stride : amountGroups - start;

			for (std::size_t idx{ start }, end{ start + len }; idx != end; ++idx) {
				std::construct_at(&ptr[idx])->clear();
			}
		});
	}

	for (std::size_t i = 0; i < threadCount; ++i)
		threads.wait_on_thread(i);
#endif
#ifdef TT_GROWING
	std::ignore = threads;
	map.clear();
#endif
}

#pragma once
#if !defined(TT_STATIC) && !defined(TT_GROWING)
#error "Table type was not defined"
#endif

#include <cstdint>

#include <array>
#include <memory>
#include <shared_mutex>

#ifdef TT_GROWING
#include "TableKey.h"
#include "TableData.h"
#endif


class TableEntry;
class Position;
class Move;
class ThreadPool;
class TableGroup;
class ProbeResult;


class TranspositionTable {
public:
	TranspositionTable() noexcept;
	TranspositionTable(const TranspositionTable&) = delete;
	TranspositionTable(TranspositionTable&&) = delete;
	TranspositionTable& operator=(const TranspositionTable&) = delete;
	TranspositionTable& operator=(TranspositionTable&&) = delete;
	~TranspositionTable() noexcept;

	void resize(size_t mbSize, ThreadPool& threads);  // Set TT size
	void clear(ThreadPool& threads);                  // Re-initialize memory, multithreaded
	int hashfull(int maxAge = 0) const;  // Approximate what fraction of entries (permille) have been written to during this root search

	void new_search();  // This must be called at the beginning of each root search to track entry aging
	std::uint8_t generation() const;  // The current age, used when writing new data to the TT
	ProbeResult probe(const Position& pos) const;  // The main method, whose retvals separate local vs global objects
#ifdef TT_STATIC
	TableGroup* first_entry(const Position& pos) const;  // This is the hash function; its only external use is memory prefetching.
#endif
#ifdef TT_GROWING
	TableEntry* first_entry(const Position& pos) const;  // This is the hash function; its only external use is memory prefetching.
#endif
	void prefetch(const Position& pos) const;

private:
	void clear_after_resize(ThreadPool& threads);                  // Re-initialize memory, multithreaded, only after resize

#ifdef TT_STATIC
	std::unique_ptr<TableGroup[]> ptr;
	std::size_t amountGroups;
	std::uint8_t generation_;
	mutable std::array<std::shared_mutex, 1024> muteces;
#endif
#ifdef TT_GROWING
	mutable std::shared_mutex mutex;
	mutable std::unordered_map<TableKey, TableEntry> map;
#endif
};

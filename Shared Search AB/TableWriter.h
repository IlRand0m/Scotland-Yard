#pragma once
#if !defined(TT_STATIC) && !defined(TT_GROWING)
#error "Table type was not defined"
#endif

#include <cstdint>

#include <shared_mutex>
#ifdef TT_GROWING
#include <unordered_map>

#include "TableKey.h"
#endif


enum class Bound : std::uint8_t;
class TableGroup;
class Position;
class Value;
class Move;
class TableEntry;


class TableWriter {
public:
#ifdef TT_STATIC
	TableWriter(TableGroup& group, std::shared_mutex& mutex) noexcept;
#endif
#ifdef TT_GROWING
	TableWriter(std::unordered_map<TableKey, TableEntry>& map, std::shared_mutex& mutex) noexcept;
#endif

	void save(const Position& pos, Value value, bool ttPV, Bound b, int d, Move m, Value staticEval, std::uint8_t gen);

private:
#ifdef TT_STATIC
	TableGroup& group;
	std::shared_mutex& mutex;
#endif
#ifdef TT_GROWING
	std::unordered_map<TableKey, TableEntry>& map;
	std::shared_mutex& mutex;
#endif
};

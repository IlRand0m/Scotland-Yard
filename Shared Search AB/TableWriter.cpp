#include "pch.h"

#include "TableWriter.h"

#include <cstdint>

#include <shared_mutex>

#ifdef TT_GROWING
#include <unordered_map>
#endif

#include "Bound.h"
#include "Move.h"
#include "Position.h"
#include "TableEntry.h"
#include "TableKey.h"
#include "Value.h"

#ifdef TT_STATIC
#include "TableGroup.h"
#endif


#ifdef TT_STATIC
TableWriter::TableWriter(TableGroup& group, std::shared_mutex& mutex) noexcept : group{ group }, mutex{ mutex } {}
#endif
#ifdef TT_GROWING
TableWriter::TableWriter(std::unordered_map<TableKey, TableEntry>& map, std::shared_mutex& mutex) noexcept : map{ map }, mutex{ mutex } {}
#endif

void TableWriter::save(const Position& pos, Value value, bool ttPV, Bound b, int d, Move m, Value staticEval, std::uint8_t gen) {
	const TableKey key{ pos };

	//lock mutex for writing before reading to get good replacement location
	std::unique_lock lock{ mutex };

#ifdef TT_STATIC
	group.best_location(key, gen).save(key, value, ttPV, b, d, m, staticEval, gen);
#endif
#ifdef TT_GROWING
	map[key].save(key, value, ttPV, b, d, m, staticEval, gen);
#endif
}

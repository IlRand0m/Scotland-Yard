#include "pch.h"

#include "TableGroup.h"

#if !defined(TT_SINGLE) && !defined(TT_DUAL)
#error "Table type was not defined"
#endif

#ifdef TT_STATIC

#include <cstdint>

#include <array>
#include <optional>
#include <shared_mutex>

#include <gsl/pointers>

#include "ProbeResult.h"
#include "TableData.h"
#include "TableEntry.h"
#include "TableKey.h"
#include "TableWriter.h"


static_assert(alignof(std::array<TableEntry, TableGroup::GroupSize>) == 1);

ProbeResult TableGroup::probe(const TableKey& key, std::shared_mutex& mutex) {
	//have to lock before doing any reading!
	std::shared_lock lock{ mutex };

	for (TableEntry& entry : m_group) {
		if (entry.not_used()) {
			//groups always fill left-to-right, finding an empty space means no more used entries, abort search
			return { std::nullopt, { *this, mutex } };
		}
		if (entry.key() == key) {
			//entry key is equal to current key, read and return
			return { entry.read(), { *this, mutex } };
		}
	}
	//no match found
	return { std::nullopt, { *this, mutex } };
}

const void* TableGroup::first() const noexcept {
	return m_group.data();
}

TableEntry& TableGroup::best_location(const TableKey& key, std::uint8_t gen) {
	ArrType::iterator replacePtr{ m_group.begin() };
	if (not replacePtr->is_used() or replacePtr->key() == key) {
		return *replacePtr;
	}
	for (ArrType::iterator iter{ std::next(replacePtr) }; iter != m_group.end(); ++iter) {
		if (not iter->is_used() or iter->key() == key) {
			return *iter;
		}
#ifdef TT_SINGLE
		if (replacePtr->depth() - 2 * replacePtr->relative_age(gen) > iter->depth() - 2 * iter->relative_age(gen)) {
			replacePtr = iter;
		}
#endif
#ifdef TT_DUAL
		if (replacePtr->max_depth() - 2 * replacePtr->relative_age(gen) > iter->max_depth() - 2 * iter->relative_age(gen)) {
			replacePtr = iter;
		}
#endif
	}
	return *replacePtr;
}

void TableGroup::clear() noexcept {
	for (TableEntry& entry : m_group) {
		entry.clear();
	}
}

TableGroup::ArrType::iterator TableGroup::begin() noexcept {
	return m_group.begin();
}

TableGroup::ArrType::iterator TableGroup::end() noexcept {
	return m_group.end();
}

TableGroup::ArrType::const_iterator TableGroup::begin() const noexcept {
	return m_group.begin();
}

TableGroup::ArrType::const_iterator TableGroup::end() const noexcept {
	return m_group.end();
}

#endif

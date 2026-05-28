#pragma once
#ifdef TT_STATIC
#include <cstdint>

#include <array>
#include <new>
#include <numeric>
#include <shared_mutex>
#include <utility>

#include "TableEntry.h"


class TableKey;
class ProbeResult;


class alignas(std::hardware_destructive_interference_size) TableGroup {
public:
	TableGroup() noexcept = default;
	TableGroup(const TableGroup&) noexcept = default;
	TableGroup(TableGroup&&) noexcept = default;
	TableGroup& operator=(const TableGroup&) noexcept = default;
	TableGroup& operator=(TableGroup&&) noexcept = default;
	~TableGroup() noexcept = default;

	ProbeResult probe(const TableKey& key, std::shared_mutex& mutex);
	const void* first() const noexcept;
	TableEntry& best_location(const TableKey& key, std::uint8_t gen);

	void clear() noexcept;

	static constexpr std::size_t GroupSize = std::max(std::lcm(sizeof(TableEntry), std::hardware_destructive_interference_size) / sizeof(TableEntry), std::size_t{ 4 });

private:
	using ArrType = std::array<TableEntry, GroupSize>;

	ArrType m_group;

public:
	ArrType::iterator begin() noexcept;
	ArrType::iterator end() noexcept;
	ArrType::const_iterator begin() const noexcept;
	ArrType::const_iterator end() const noexcept;
};
#endif

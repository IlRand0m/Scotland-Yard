#pragma once
#if !defined(TT_SINGLE) && !defined(TT_DUAL)
#error "Table type was not defined"
#endif

#include <cstdint>

#include "Bound.h"
#include "MoveStorage.h"
#include "TableKey.h"
#include "Value.h"


class Position;
class Move;
class TableData;


class TableEntry {
public:
#pragma warning(suppress: 26495) //want uninitialized data for fast TT construction
	TableEntry() noexcept = default;
	TableEntry(const TableEntry&) noexcept = default;
	TableEntry(TableEntry&&) noexcept = default;
	TableEntry& operator=(const TableEntry&) noexcept = default;
	TableEntry& operator=(TableEntry&&) noexcept = default;
	~TableEntry() noexcept = default;

#ifdef TT_SINGLE
	int depth() const noexcept;
#endif
#ifdef TT_DUAL
	int max_depth() const noexcept;
#endif
	const TableKey& key() const noexcept;
	bool is_used() const noexcept;
	bool not_used() const noexcept;
	TableData read() const noexcept;

	void clear() noexcept;
	void save(const TableKey& key, Value value, bool ttPV, Bound b, int d, Move m, Value staticEval, std::uint8_t gen);
	void save(const Position& pos, Value value, bool ttPV, Bound b, int d, Move m, Value staticEval, std::uint8_t gen);

	std::uint8_t relative_age(std::uint8_t generation) const noexcept;

private:
	TableKey m_key;
#ifdef TT_SINGLE
	Value m_value;
#endif
#ifdef TT_DUAL
	Value m_atLeast;
	Value m_atMost;
#endif
	Value m_eval;
	MoveStorage m_move;
#ifdef TT_SINGLE
	std::int8_t m_depth;
	Bound m_bound;
#endif
#ifdef TT_DUAL
	std::int8_t m_depthAtLeast;
	std::int8_t m_depthAtMost;
#endif
	bool m_pv;
	std::uint8_t m_generation;
};

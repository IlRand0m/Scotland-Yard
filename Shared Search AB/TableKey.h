#pragma once
#if !defined(POSITION_ALTERNATIVES) && !defined(POSITION_OMNISCIENT)
#error "Position type was not defined"
#endif

#include <cstdint>

#ifdef POSITION_ALTERNATIVES
#include "AltPosBitset.h"
#endif


class Position;


class TableKey {
public:
	TableKey() noexcept = default;
	TableKey(const TableKey&) noexcept = default;
	TableKey(TableKey&&) noexcept = default;
	TableKey& operator=(const TableKey&) noexcept = default;
	TableKey& operator=(TableKey&&) noexcept = default;
	~TableKey() noexcept = default;

	/*implicit*/ TableKey(const Position& pos) noexcept;

	void clear() noexcept;

	friend bool operator==(const TableKey& l, const TableKey& r) noexcept;
	friend struct std::hash<TableKey>;

private:
	std::uint8_t m_fPos;
	std::uint8_t m_d1Pos;
	std::uint8_t m_d2Pos;
	std::uint8_t m_d3Pos;
	std::uint8_t m_d4Pos;
	std::uint8_t m_d5Pos;

	std::uint8_t m_fTax;
	std::uint8_t m_fBus;
	std::uint8_t m_fUnd;
	std::uint8_t m_fBla;
	std::uint8_t m_fDou;

	std::uint8_t m_d1Tax;
	std::uint8_t m_d1Bus;
	std::uint8_t m_d1Und;

	std::uint8_t m_d2Tax;
	std::uint8_t m_d2Bus;
	std::uint8_t m_d2Und;

	std::uint8_t m_d3Tax;
	std::uint8_t m_d3Bus;
	std::uint8_t m_d3Und;

	std::uint8_t m_d4Tax;
	std::uint8_t m_d4Bus;
	std::uint8_t m_d4Und;

	std::uint8_t m_d5Tax;
	std::uint8_t m_d5Bus;
	std::uint8_t m_d5Und;

	std::uint8_t m_ply;

#ifdef POSITION_ALTERNATIVES
	AltPosBitset m_altPosBitset;
#endif
};

bool operator==(const TableKey& l, const TableKey& r) noexcept;

namespace std {
	template<>
	struct hash<TableKey> {
		size_t operator()(const TableKey& key) const noexcept;
	};
}

extern template struct std::hash<TableKey>;

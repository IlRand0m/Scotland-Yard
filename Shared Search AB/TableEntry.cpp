#include "pch.h"

#include "TableEntry.h"

#include <immintrin.h>

#include <cstdint>

#include "Bound.h"
#include "Move.h"
#include "TableData.h"
#include "TableKey.h"
#include "Value.h"
#include "util.h"


static_assert(alignof(TableEntry) == 1);
static_assert(sizeof(TableEntry) % 64 != 0);


#ifdef TT_SINGLE
int TableEntry::depth() const noexcept {
	return m_depth;
}
#endif

#ifdef TT_DUAL
int TableEntry::max_depth() const noexcept {
	return std::max(m_depthAtLeast, m_depthAtMost);
}
#endif

const TableKey& TableEntry::key() const noexcept {
	return m_key;
}

bool TableEntry::is_used() const noexcept {
	return not not_used();
}

bool TableEntry::not_used() const noexcept {
	if constexpr (32 < sizeof(TableEntry) and sizeof(TableEntry) <= 64) {
		const unsigned char* t{ reinterpret_cast<const unsigned char*>(this) };
		const __m256i d0{ _mm256_loadu_si256(reinterpret_cast<const __m256i*>(t)) };
		const __m256i d1{ _mm256_loadu_si256(reinterpret_cast<const __m256i*>(t + sizeof(TableEntry) - 32)) };
		const __m256i d{ _mm256_or_si256(d0, d1) };
		return _mm256_testz_si256(d, d);
	} else if constexpr (64 < sizeof(TableEntry) and sizeof(TableEntry) <= 96) {
		const unsigned char* t{ reinterpret_cast<const unsigned char*>(this) };
		const __m256i d0{ _mm256_loadu_si256(reinterpret_cast<const __m256i*>(t)) };
		const __m256i d1{ _mm256_loadu_si256(reinterpret_cast<const __m256i*>(t + 32)) };
		const __m256i d2{ _mm256_loadu_si256(reinterpret_cast<const __m256i*>(t + sizeof(TableEntry) - 32)) };
		const __m256i d{ _mm256_or_si256(d2, _mm256_or_si256(d0, d1)) };
		return _mm256_testz_si256(d, d);
	} else {
		const unsigned char* t{ reinterpret_cast<const unsigned char*>(this) };
		unsigned char a{ 0 };
		for (const unsigned char* i{ t }; i != t + sizeof(TableEntry); ++i) {
			a |= *i;
		}
		return a == 0;
	}
}

TableData TableEntry::read() const noexcept {
#ifdef TT_SINGLE
	return { m_value, m_eval, m_move, m_depth, m_bound, m_pv };
#endif
#ifdef TT_DUAL
	return { m_atLeast, m_atMost, m_eval, m_move, m_depthAtLeast, m_depthAtMost, m_pv };
#endif
}

void TableEntry::clear() noexcept {
#ifdef TT_SINGLE
	m_key.clear();
	m_value.clear();
	m_eval.clear();
	m_move.clear();
	m_depth = 0;
	m_bound = Bound::None;
	m_generation = 0;
#endif
#ifdef TT_DUAL
	m_key.clear();
	m_atLeast.clear();
	m_atMost.clear();
	m_eval.clear();
	m_move.clear();
	m_depthAtLeast = 0;
	m_depthAtMost = 0;
	m_generation = 0;
#endif
}

void TableEntry::save(const TableKey& key, Value value, bool ttPV, Bound b, int d, Move m, Value staticEval, std::uint8_t gen) {
#ifdef TT_SINGLE
	if (m_key != key or b == Bound::Exact or d + 2 * ttPV > m_depth - 4) {
		//different position, assume this is intentional by TableGroup selection algorithm

		m_key = key;
		m_eval = staticEval;
		m_move = m;

		m_value = value;
		m_bound = b;
		m_depth = util::narrow<std::int8_t>(d);
	} else if (m_key == key and m_depth <= d) {
		//same position, update if depth is equal or better
		m_move = m;
		m_value = value;
		m_bound = b;
		m_depth = util::narrow<std::int8_t>(d);
	}
#endif
#ifdef TT_DUAL
	if (m_key != key or b == Bound::Exact or d + 2 * ttPV > std::max(m_depthAtMost, m_depthAtLeast) - 4) {
		//different position, assume this is intentional by TableGroup selection algorithm

		m_key = key;
		m_eval = staticEval;
		m_move = m;

		if ((b & Bound::AtMost) == Bound::AtMost) {
			m_atMost = value;
			m_depthAtMost = util::narrow<std::int8_t>(d);
		} else {
			m_atMost = Values::None;
			m_depthAtMost = -128;
		}

		if ((b & Bound::AtLeast) == Bound::AtLeast) {
			m_atLeast = value;
			m_depthAtLeast = util::narrow<std::int8_t>(d);
		} else {
			m_atLeast = Values::None;
			m_depthAtLeast = -128;
		}
	} else if (m_key == key) {
		//same position, update stats only if depth is higher or same

		//check(m_eval == staticEval);//static eval should not change, this might still fail if it had to be recomputed and random play gave a different result (doesn't work with multiple threads!)

		if (d >= std::max(m_depthAtLeast, m_depthAtMost)) {
			//use ttMove from highest depth search
			m_move = m;
		}

		if ((b & Bound::AtMost) == Bound::AtMost) {
			if (m_depthAtMost < d) {
				m_atMost = value;
			} else if (m_depthAtMost == d) {
				//assume every update has a reason
				/*check(value <= m_atMost);
				m_atMost = std::min(m_atMost, value);*/
				m_atMost = value;
			}
			m_depthAtMost = std::max(m_depthAtMost, util::narrow<std::int8_t>(d));
		}

		if ((b & Bound::AtLeast) == Bound::AtLeast) {
			if (m_depthAtLeast < d) {
				m_atLeast = value;
			} else if (m_depthAtLeast == d) {
				//assume every update has a reason
				/*check(value >= m_atLeast);
				m_atLeast = std::max(m_atLeast, value);*/
				m_atLeast = value;
			}
			m_depthAtLeast = std::max(m_depthAtLeast, util::narrow<std::int8_t>(d));
		}
	}
#endif

	m_generation = gen;
}

void TableEntry::save(const Position& pos, Value value, bool ttPV, Bound b, int d, Move m, Value staticEval, std::uint8_t gen) {
	save(TableKey{ pos }, value, ttPV, b, d, m, staticEval, gen);
}

std::uint8_t TableEntry::relative_age(std::uint8_t generation) const noexcept {
	return generation - m_generation;
}

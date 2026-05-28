#include "pch.h"

#include "TableKey.h"

#if !defined(POSITION_ALTERNATIVES) && !defined(POSITION_OMNISCIENT)
#error "Position type was not defined"
#endif

#include <immintrin.h>
#include <emmintrin.h>
#include <smmintrin.h>

#include <bit>
#include <type_traits>
#include <utility>

#include "Position.h"
#include "fixed_hash.h"


static_assert(std::is_trivial_v<TableKey>, "HashKey must be trivial for fast TT construction and resize!");
static_assert(alignof(TableKey) == 1);
static_assert(std::endian::native == std::endian::little);


TableKey::TableKey(const Position& pos) noexcept :
	m_fPos{ pos.m_fPos }, m_d1Pos{ pos.m_d1Pos }, m_d2Pos{ pos.m_d2Pos }, m_d3Pos{ pos.m_d3Pos }, m_d4Pos{ pos.m_d4Pos }, m_d5Pos{ pos.m_d5Pos },
	m_fTax{ pos.m_fTax }, m_fBus{ pos.m_fBus }, m_fUnd{ pos.m_fUnd }, m_fBla{ pos.m_fBla }, m_fDou{ pos.m_fDou },
	m_d1Tax{ pos.m_d1Tax }, m_d1Bus{ pos.m_d1Bus }, m_d1Und{ pos.m_d1Und },
	m_d2Tax{ pos.m_d2Tax }, m_d2Bus{ pos.m_d2Bus }, m_d2Und{ pos.m_d2Und },
	m_d3Tax{ pos.m_d3Tax }, m_d3Bus{ pos.m_d3Bus }, m_d3Und{ pos.m_d3Und },
	m_d4Tax{ pos.m_d4Tax }, m_d4Bus{ pos.m_d4Bus }, m_d4Und{ pos.m_d4Und },
	m_d5Tax{ pos.m_d5Tax }, m_d5Bus{ pos.m_d5Bus }, m_d5Und{ pos.m_d5Und },
	m_ply{ pos.m_ply }
#ifdef POSITION_ALTERNATIVES
	, m_altPosBitset{ pos.m_altPosBitset }
#endif
{}

void TableKey::clear() noexcept {
#ifdef POSITION_ALTERNATIVES
	static_assert(sizeof(TableKey) == 52);

	unsigned char* p{ reinterpret_cast<unsigned char*>(this) };
	const __m256i z{ _mm256_setzero_si256() };
	_mm256_storeu_si256(reinterpret_cast<__m256i*>(p + sizeof(TableKey) - 32), z);
	_mm256_storeu_si256(reinterpret_cast<__m256i*>(p), z);
#endif
#ifdef POSITION_OMNISCIENT
	static_assert(sizeof(TableKey) == 27);

	unsigned char* p{ reinterpret_cast<unsigned char*>(this) };
	const __m128i z{ _mm_setzero_si128() };
	_mm_storeu_si128(reinterpret_cast<__m128i*>(p + sizeof(TableKey) - 16), z);
	_mm_storeu_si128(reinterpret_cast<__m128i*>(p), z);
#endif



	std::ignore = m_fPos;
	std::ignore = m_d1Pos;
	std::ignore = m_d2Pos;
	std::ignore = m_d3Pos;
	std::ignore = m_d4Pos;
	std::ignore = m_d5Pos;

	std::ignore = m_fTax;
	std::ignore = m_fBus;
	std::ignore = m_fUnd;
	std::ignore = m_fBla;
	std::ignore = m_fDou;

	std::ignore = m_d1Tax;
	std::ignore = m_d1Bus;
	std::ignore = m_d1Und;

	std::ignore = m_d2Tax;
	std::ignore = m_d2Bus;
	std::ignore = m_d2Und;

	std::ignore = m_d3Tax;
	std::ignore = m_d3Bus;
	std::ignore = m_d3Und;

	std::ignore = m_d4Tax;
	std::ignore = m_d4Bus;
	std::ignore = m_d4Und;

	std::ignore = m_d5Tax;
	std::ignore = m_d5Bus;
	std::ignore = m_d5Und;

	std::ignore = m_ply;

#ifdef POSITION_ALTERNATIVES
	std::ignore = m_altPosBitset;
#endif
}

bool operator==(const TableKey& l, const TableKey& r) noexcept {
#ifdef POSITION_ALTERNATIVES
	static_assert(sizeof(TableKey) == 52);

	const unsigned char* r_{ reinterpret_cast<const unsigned char*>(&r) };
	const unsigned char* l_{ reinterpret_cast<const unsigned char*>(&l) };

	__m256i ymm0{ _mm256_loadu_si256(reinterpret_cast<const __m256i*>(r_)) };
	__m256i ymm1{ _mm256_loadu_si256(reinterpret_cast<const __m256i*>(r_ + sizeof(TableKey) - 32)) };
	ymm1 = _mm256_xor_si256(ymm1, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(l_ + sizeof(TableKey) - 32)));
	ymm0 = _mm256_xor_si256(ymm0, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(l_)));
	ymm0 = _mm256_or_si256(ymm0, ymm1);

	return _mm256_testz_si256(ymm0, ymm0);
#endif
#ifdef POSITION_OMNISCIENT
	static_assert(sizeof(TableKey) == 27);

	const unsigned char* r_{ reinterpret_cast<const unsigned char*>(&r) };
	const unsigned char* l_{ reinterpret_cast<const unsigned char*>(&l) };

	__m128i xmm0{ _mm_loadu_si128(reinterpret_cast<const __m128i*>(r_)) };
	__m128i xmm1{ _mm_loadu_si128(reinterpret_cast<const __m128i*>(r_ + sizeof(TableKey) - 16)) };
	xmm1 = _mm_xor_si128(xmm1, _mm_loadu_si128(reinterpret_cast<const __m128i*>(l_ + sizeof(TableKey) - 16)));
	xmm0 = _mm_xor_si128(xmm0, _mm_loadu_si128(reinterpret_cast<const __m128i*>(l_)));
	xmm0 = _mm_or_si128(xmm0, xmm1);

	return _mm_testz_si128(xmm0, xmm0);
#endif
}

std::size_t std::hash<TableKey>::operator()(const TableKey& key) const noexcept {
	return fixed_hash::hash(key);
}

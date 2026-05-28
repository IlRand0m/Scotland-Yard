#include "pch.h"
#include <ammintrin.h>
#include <array>
#include <bit>
#include <climits>
#include <cstdint>
#include <cstring>
#include <emmintrin.h>
#include <immintrin.h>
#include <intrin0.inl.h>
#include <nmmintrin.h>
#include <smmintrin.h>
#include <type_traits>
#include <utility>
#include "AltPosBitset.h"
#include "ConditionCheck.h"


static_assert(std::is_trivial_v<AltPosBitset>);
static_assert(alignof(AltPosBitset) == 1);


void AltPosBitset::set(unsigned idx) noexcept {
	check(idx < 199, __FILE__, __LINE__);
	const unsigned byteIdx{ idx / 8 };
	const unsigned bitIdx{ idx % 8 };
	std::uint8_t mask{ 1 };
	mask <<= bitIdx;
	m_arr[byteIdx] |= mask;
}

void AltPosBitset::clear(unsigned idx) noexcept {
	check(idx < 199, __FILE__, __LINE__);
	const unsigned byteIdx{ idx / 8 };
	const unsigned bitIdx{ idx % 8 };
	std::uint8_t mask{ 1 };
	mask <<= bitIdx;
	mask = ~mask;
	m_arr[byteIdx] &= mask;
}

bool AltPosBitset::get(unsigned idx) const noexcept {
	check(idx < 199, __FILE__, __LINE__);
	const unsigned byteIdx{ idx / 8 };
	const unsigned bitIdx{ idx % 8 };
	std::uint8_t mask{ 1 };
	mask <<= bitIdx;
	const int bit{ m_arr[byteIdx] & mask };
	return bit != 0;
}

unsigned AltPosBitset::extract_first() noexcept {
	constexpr bool IsLittleEndian = std::endian::native == std::endian::little;

	if constexpr (IsLittleEndian) {
		std::uint8_t* data{ m_arr.data() };
#if defined(_WIN64) || (defined(SIZE_MAX) && SIZE_MAX == UINT64_MAX)
		std::uint64_t v{ 0 };
		std::memcpy(&v, data, sizeof(v));
		if (v != 0) {
			const std::uint64_t t = _tzcnt_u64(v);
			v = _blsr_u64(v);
			std::memcpy(data, &v, sizeof(v));
			return static_cast<unsigned>(t);
		}
		std::memcpy(&v, data + 8, sizeof(v));
		if (v != 0) {
			const std::uint64_t t = _tzcnt_u64(v);
			v = _blsr_u64(v);
			std::memcpy(data + 8, &v, sizeof(v));
			return static_cast<unsigned>(t + 64);
		}
		std::memcpy(&v, data + 16, sizeof(v));
		if (v != 0) {
			const std::uint64_t t = _tzcnt_u64(v);
			v = _blsr_u64(v);
			std::memcpy(data + 16, &v, sizeof(v));
			return static_cast<unsigned>(t + 128);
		}
#else
		std::uint32_t v{ 0 };
		std::memcpy(&v, data, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data, &v, sizeof(v));
			return t;
		}
		std::memcpy(&v, data + 4, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data + 4, &v, sizeof(v));
			return t + 32;
		}
		std::memcpy(&v, data + 8, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data + 8, &v, sizeof(v));
			return t + 64;
		}
		std::memcpy(&v, data + 12, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data + 12, &v, sizeof(v));
			return t + 96;
		}
		std::memcpy(&v, data + 16, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data + 16, &v, sizeof(v));
			return t + 128;
		}
		std::memcpy(&v, data + 20, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data + 20, &v, sizeof(v));
			return t + 160;
		}
#endif
		unsigned char last = data[24];
		if (last != 0) {
			const std::uint32_t t = _tzcnt_u32(last);
			last = static_cast<unsigned char>(_blsr_u32(last));
			data[24] = last;
			return t + 192;
		}
	} else {
		for (unsigned i{ 0 }; i < 25; ++i) {
			std::uint8_t& v{ m_arr.at(i) };
			if (v == 0) {
				continue;
			}
			const int t{ std::countr_zero(v) };
			v &= v - 1;
			return i * 8 + t;
		}
	}

	return 199;
}

unsigned AltPosBitset::extract_next(unsigned lastExtracted) noexcept {
	unsigned char* data = m_arr.data();
#if defined(_WIN64) || (defined(SIZE_MAX) && SIZE_MAX == UINT64_MAX)
	std::uint64_t v{ 0 };
	switch ((lastExtracted + 1) / 64) {
	case 0:
		std::memcpy(&v, data, sizeof(v));
		if (v != 0) {
			const std::uint64_t t = _tzcnt_u64(v);
			v = _blsr_u64(v);
			std::memcpy(data, &v, sizeof(v));
			return static_cast<unsigned>(t);
		}
		[[fallthrough]];
	case 1:
		std::memcpy(&v, data + 8, sizeof(v));
		if (v != 0) {
			const std::uint64_t t = _tzcnt_u64(v);
			v = _blsr_u64(v);
			std::memcpy(data + 8, &v, sizeof(v));
			return static_cast<unsigned>(t + 64);
		}
		[[fallthrough]];
	case 2:
		std::memcpy(&v, data + 16, sizeof(v));
		if (v != 0) {
			const std::uint64_t t = _tzcnt_u64(v);
			v = _blsr_u64(v);
			std::memcpy(data + 16, &v, sizeof(v));
			return static_cast<unsigned>(t + 128);
		}
		[[fallthrough]];
	case 3:
	{
		unsigned char last = data[24];
		if (last != 0) {
			const std::uint32_t t = _tzcnt_u32(last);
			last = static_cast<unsigned char>(_blsr_u32(last));
			data[24] = last;
			return t + 192;
		}
	}
	break;
	default:
		std::unreachable();
	}
#else
	std::uint32_t v{ 0 };
	switch ((lastExtracted + 1) / 32) {
	case 0:
		std::memcpy(&v, data, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data, &v, sizeof(v));
			return t;
		}
		[[fallthrough]];
	case 1:
		std::memcpy(&v, data + 4, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data + 4, &v, sizeof(v));
			return t + 32;
		}
		[[fallthrough]];
	case 2:
		std::memcpy(&v, data + 8, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data + 8, &v, sizeof(v));
			return t + 64;
		}
		[[fallthrough]];
	case 3:
		std::memcpy(&v, data + 12, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data + 12, &v, sizeof(v));
			return t + 96;
		}
		[[fallthrough]];
	case 4:
		std::memcpy(&v, data + 16, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data + 16, &v, sizeof(v));
			return t + 128;
		}
		[[fallthrough]];
	case 5:
		std::memcpy(&v, data + 20, sizeof(v));
		if (v != 0) {
			const std::uint32_t t = _tzcnt_u32(v);
			v = _blsr_u32(v);
			std::memcpy(data + 20, &v, sizeof(v));
			return t + 160;
		}
		[[fallthrough]];
	case 6:
	{
		unsigned char last = data[24];
		if (last != 0) {
			const std::uint32_t t = _tzcnt_u32(last);
			last = static_cast<unsigned char>(_blsr_u32(last));
			data[24] = last;
			return t + 192;
		}
	}
	break;
	default:
		std::unreachable();
	}
#endif
	return 199;
}

void AltPosBitset::gather(const std::array<std::uint8_t, 200>& source) noexcept {
	const unsigned char* src = source.data();
	unsigned char* dst = m_arr.data();

	const __m256i s0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src + 0));
	const unsigned v0 = _mm256_movemask_epi8(s0);
	std::memcpy(dst, &v0, sizeof(v0));

	const __m256i s1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src + 32));
	const unsigned v1 = _mm256_movemask_epi8(s1);
	std::memcpy(dst + 4, &v1, sizeof(v1));

	const __m256i s2 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src + 64));
	const unsigned v2 = _mm256_movemask_epi8(s2);
	std::memcpy(dst + 8, &v2, sizeof(v2));

	const __m256i s3 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src + 96));
	const unsigned v3 = _mm256_movemask_epi8(s3);
	std::memcpy(dst + 12, &v3, sizeof(v3));

	const __m256i s4 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src + 128));
	const unsigned v4 = _mm256_movemask_epi8(s4);
	std::memcpy(dst + 16, &v4, sizeof(v4));

	const __m256i s5 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src + 160));
	const unsigned v5 = _mm256_movemask_epi8(s5);
	std::memcpy(dst + 20, &v5, sizeof(v5));

	const __m256i s6 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src + 168));
	const unsigned v6 = _mm256_movemask_epi8(s6);
	std::memcpy(dst + 21, &v6, sizeof(v6));
}

unsigned AltPosBitset::count() const noexcept {
	unsigned result{ 0 };
	const unsigned char* data = m_arr.data();
#if defined(_WIN64) || (defined(SIZE_MAX) && SIZE_MAX == UINT64_MAX)
	std::uint64_t v = 0;
	std::memcpy(&v, data, sizeof(v));
	result += static_cast<unsigned>(_mm_popcnt_u64(v));
	std::memcpy(&v, data + 8, sizeof(v));
	result += static_cast<unsigned>(_mm_popcnt_u64(v));
	std::memcpy(&v, data + 16, sizeof(v));
	result += static_cast<unsigned>(_mm_popcnt_u64(v));
#else
	std::uint32_t v = 0;
	std::memcpy(&v, data, sizeof(v));
	result += _mm_popcnt_u32(v);
	std::memcpy(&v, data + 4, sizeof(v));
	result += _mm_popcnt_u32(v);
	std::memcpy(&v, data + 8, sizeof(v));
	result += _mm_popcnt_u32(v);
	std::memcpy(&v, data + 12, sizeof(v));
	result += _mm_popcnt_u32(v);
	std::memcpy(&v, data + 16, sizeof(v));
	result += _mm_popcnt_u32(v);
	std::memcpy(&v, data + 20, sizeof(v));
	result += _mm_popcnt_u32(v);
#endif
	result += _mm_popcnt_u32(data[24]);
	return result;
}

void AltPosBitset::clear() noexcept {
	unsigned char* p{ m_arr.data() };
	const __m128i z{ _mm_setzero_si128() };
	_mm_storeu_si128(reinterpret_cast<__m128i*>(p + 9), z);
	_mm_storeu_si128(reinterpret_cast<__m128i*>(p), z);
}

bool operator==(const AltPosBitset& l, const AltPosBitset& r) noexcept {
	const unsigned char* r_{ r.m_arr.data() };
	const unsigned char* l_{ l.m_arr.data() };
	__m128i xmm0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(r_));
	__m128i xmm1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(r_ + 9));
	xmm1 = _mm_xor_si128(xmm1, _mm_loadu_si128(reinterpret_cast<const __m128i*>(l_ + 9)));
	xmm0 = _mm_xor_si128(xmm0, _mm_loadu_si128(reinterpret_cast<const __m128i*>(l_)));
	xmm0 = _mm_or_si128(xmm0, xmm1);
	return _mm_testz_si128(xmm0, xmm0);
}

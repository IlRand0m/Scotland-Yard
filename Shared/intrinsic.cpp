#include "pch.h"

#include "intrinsic.h"

#include <immintrin.h>
#include <intrin.h>

#include <cstdint>

#include <limits>


#if UINTPTR_MAX == UINT64_MAX
#define IS_64
#elif UINTPTR_MAX == UINT32_MAX
#define IS_32
#else
#error "Must be either 64 or 32 bit!"
#endif


namespace intrinsic {
	namespace {
		template <class T>
		class Mult;

		template <>
		class Mult <std::uint32_t> {
		public:
			static inline constexpr std::uint32_t Basic = 0x9e3779b9;
			static inline constexpr std::uint32_t Prime = 0x9e3779b1;
		};

		template <>
		class Mult <std::uint64_t> {
		public:
			static inline constexpr std::uint64_t Basic = 0x9e3779b97f4a7c15;
			static inline constexpr std::uint64_t Prime = 0x9e3779b97f4a7c55;
		};
	}

    std::uint32_t reset_lowest_set_bit(std::uint32_t x) noexcept {
        return _blsr_u32(x);
    }

	std::uint32_t trailing_zero_count(std::uint32_t x) noexcept {
		return _tzcnt_u32(x);
	}

    std::uint64_t reset_lowest_set_bit(std::uint64_t x) noexcept {
		return (x - 1) & x;
	}

	std::uint64_t trailing_zero_count(std::uint64_t x) noexcept {
#ifdef IS_64
		return _tzcnt_u64(x);
#else
		std::uint32_t lo{ static_cast<std::uint32_t>(x) };
		std::uint32_t hi{ static_cast<std::uint32_t>(x >> 32) };
		const bool loZero{ lo == 0 };
		lo = _tzcnt_u32(lo);
		hi = _tzcnt_u32(hi);
		std::uint32_t r{ loZero ? hi : 0 };
		r += lo;
		return r;
#endif
	}
	
	std::int64_t llround(float x) noexcept {
#ifdef IS_64
		return _mm_cvtss_si64(_mm_set_ss(x));
#else
		return _mm_cvtss_si32(_mm_set_ss(x));
#endif
	}

    std::size_t hash_to_startgroup(std::size_t hash, std::size_t groups) noexcept {
		hash *= Mult<std::size_t>::Basic;
		hash >>= std::numeric_limits<std::size_t>::digits - intrinsic::trailing_zero_count(groups);

		return hash;
    }
}

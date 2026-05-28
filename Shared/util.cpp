#include "pch.h"

#include "util.h"

#include <intrin.h>

#include <cctype>
#include <cstdint>

#include <algorithm>
#include <span>

#include <gsl/span>


namespace util {
	template<>
	void prefetch<Hint::NTA>(const void* ptr) noexcept {
		_mm_prefetch(static_cast<const char*>(ptr), _MM_HINT_NTA);
	}
	template<>
	void prefetch<Hint::T0>(const void* ptr) noexcept {
		_mm_prefetch(static_cast<const char*>(ptr), _MM_HINT_T0);
	}
	template<>
	void prefetch<Hint::T1>(const void* ptr) noexcept {
		_mm_prefetch(static_cast<const char*>(ptr), _MM_HINT_T1);
	}
	template<>
	void prefetch<Hint::T2>(const void* ptr) noexcept {
		_mm_prefetch(static_cast<const char*>(ptr), _MM_HINT_T2);
	}


	void tolower(gsl::span<char> str) {
		std::transform(str.begin(), str.end(), str.begin(), [] (char ch) {
			return util::narrow<char>(std::tolower(static_cast<int>(static_cast<unsigned char>(ch))));
		});
	}
}

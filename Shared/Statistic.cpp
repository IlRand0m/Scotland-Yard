#include "pch.h"

#include "Statistic.h"

#include <emmintrin.h>

#include <cmath>
#include <cstdint>

#include <limits>


Statistic::Statistic() noexcept = default;
Statistic::Statistic(const Statistic&) noexcept = default;
Statistic::Statistic(Statistic&&) noexcept = default;
Statistic& Statistic::operator=(const Statistic&) noexcept = default;
Statistic& Statistic::operator=(Statistic&&) noexcept = default;
Statistic::~Statistic() noexcept = default;

Statistic::Statistic(std::int64_t val) noexcept : m_stat{ static_cast<double>(val) } {}

Statistic& Statistic::operator=(std::int64_t val) noexcept {
	m_stat = static_cast<double>(val);
	return *this;
}

Statistic::operator std::int64_t() const noexcept {
#if SIZE_MAX == UINT64_MAX
	const std::int64_t result{ _mm_cvtsd_si64(_mm_load_sd(&m_stat)) };
	return result;
#else
	return std::llround(m_stat);
#endif
}

Statistic& Statistic::operator<<(std::int64_t nVal) noexcept {
	constexpr std::int64_t Limit{ 16384 };
	static_assert((Limit * Limit) <= 1+(std::numeric_limits<int>::max() / 8));
	constexpr double Scale{ Limit * Limit };

	const double scale{ 1 - (m_stat * m_stat / Scale) };

	m_stat += scale * nVal;

	return *this;
}

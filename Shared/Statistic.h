#pragma once
#include <cstdint>

class Statistic {
public:
	Statistic() noexcept;
	Statistic(const Statistic&) noexcept;
	Statistic(Statistic&&) noexcept;
	Statistic& operator=(const Statistic&) noexcept;
	Statistic& operator=(Statistic&&) noexcept;
	~Statistic() noexcept;

	explicit Statistic(std::int64_t val) noexcept;
	Statistic& operator=(std::int64_t val) noexcept;
	explicit operator std::int64_t() const noexcept;
	Statistic& operator<<(std::int64_t nVal) noexcept;

private:
	double m_stat = 0.0;
};

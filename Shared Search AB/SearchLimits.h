#pragma once
#include <cstdint>

#include <iosfwd>

#include "TimeTypes.h"


namespace Search {
	class Limits {
	public:
		Limits() noexcept;
		Limits(const Limits&) noexcept;
		Limits(Limits&&) noexcept;
		Limits& operator=(const Limits&) noexcept;
		Limits& operator=(Limits&&) noexcept;
		~Limits() noexcept;

		explicit Limits(std::istream& is);

		bool use_time_management() const noexcept;

		std::uintmax_t m_nodes = 0;
		TimePoint m_start = {};
		Duration m_maxtime = {};
		int m_depth = 0;
		bool m_infinite = false;
	};
}

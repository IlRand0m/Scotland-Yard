#include "pch.h"

#include "SearchLimits.h"

#include <chrono>
#include <iomanip>
#include <iosfwd>
#include <istream>
#include <string>

#include "SYIEngine.h"
#include "SyncIostream.h"
#include "TimeTypes.h"


namespace Search {
	Limits::Limits() noexcept = default;
	Limits::Limits(const Limits&) noexcept = default;
	Limits::Limits(Limits&&) noexcept = default;
	Limits& Limits::operator=(const Limits&) noexcept = default;
	Limits& Limits::operator=(Limits&&) noexcept = default;
	Limits::~Limits() noexcept = default;

	Limits::Limits(std::istream& is) : m_start{ std::chrono::high_resolution_clock::now() } {
		std::string token{};

		while (is >> token) {
			token = SYIEngine::to_lower(token);
			if (token == "depth") {
				is >> m_depth;
			} else if (token == "time") {
				std::chrono::milliseconds::rep millis;
				is >> millis;
				m_maxtime = std::chrono::milliseconds{ millis };
			} else if (token == "nodes") {
				is >> m_nodes;
			} else if (token == "infinite") {
				m_infinite = true;;
			} else {
				sync_cout << "Unknown go option: " << token << std::endl;
				return;
			}
		}

		if (not m_depth and m_maxtime.count() == 0 and not m_nodes and not m_infinite) {
			m_infinite = true;//pure "go" command is implicitly infinite
		}
	}

	bool Limits::use_time_management() const noexcept {
		return m_maxtime != Duration{ 0 };
	}
}

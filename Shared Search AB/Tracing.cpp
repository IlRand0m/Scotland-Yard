#include "pch.h"

#include "Tracing.h"

#include <cstdint>

#include <algorithm>
#include <array>
#include <ostream>
#include <set>
#include <utility>


namespace {
	static inline constexpr bool DoTraceOutput{ false };
}

std::array<std::array<Trace, 2000>, 2> Tracing::counts{};

void Tracing::clear() {
	for (std::array<Trace, 2000>& count : counts) {
		for (Trace& tr : count) {
			tr.successes.store(0, std::memory_order::relaxed);
			tr.visits.store(0, std::memory_order::relaxed);
		}
	}
}

void Tracing::write(std::ostream& os) {
	if constexpr (DoTraceOutput) {
		std::set<int> lines{};
		for (std::array<Trace, 2000>&count : counts) {
			for (int i{ 0 }; std::cmp_less(i, count.size()); ++i) {
				if (count.at(i).visits > 0) {
					lines.insert(i);
				}
			}
		}

		for (const int line : lines) {
			os << "info " << line << ": ";

			const Trace& ft{ counts.back().at(line) };
			os << ft.successes << '/' << ft.visits << " (" << static_cast<double>(ft.successes) * 100 / std::max<std::uintmax_t>(ft.visits.load(), 1) << ')';

			os << ' ';

			const Trace& dt{ counts.front().at(line) };
			os << dt.successes << '/' << dt.visits << " (" << static_cast<double>(dt.successes) * 100 / std::max<std::uintmax_t>(dt.visits.load(), 1) << ')';

			os << '\n';
		}
	}
}

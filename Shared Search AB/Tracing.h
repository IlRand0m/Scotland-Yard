#pragma once
#include <array>
#include <atomic>
#include <iosfwd>


struct Trace {
public:
	std::atomic_uintmax_t successes = 0;
	std::atomic_uintmax_t visits = 0;
};

class Tracing {
public:
	~Tracing() = delete;

	template <bool IsTF>
	static bool trace(int line, bool success) {
		std::array<Trace, 2000>& count{ counts[IsTF] };
		Trace& tr{ count.at(line) };
		tr.successes.fetch_add(success, std::memory_order::relaxed);
		tr.visits.fetch_add(1, std::memory_order::relaxed);
		return success;
	}

	static void clear();

	static void write(std::ostream& os);

private:
	static std::array<std::array<Trace, 2000>, 2> counts;
};

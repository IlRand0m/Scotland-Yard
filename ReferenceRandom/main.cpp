#include "pch.h"

#include <cstdint>

#include <array>
#include <ios>
#include <iosfwd>
#include <iostream>
#include <istream>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include <gsl/span>

#include "ConditionCheck.h"
#include "Exceptions.h"
#include "Move.h"
#include "MoveGen.h"
#include "Position.h"


namespace {
	using re_t = std::mt19937_64;
	using distr_t = std::uniform_int_distribution<std::size_t>;

	void go(const Position& pos, std::istream&, re_t& re, distr_t& distr) {
		const std::vector<Move> moves{ MoveGen::moves(pos) };
		check(not moves.empty(), __FILE__, __LINE__);
		distr.param(distr_t::param_type{ 0, moves.size() - 1 });
		Move chosenMove{ moves.at(distr(re)) };
		std::cout << "bestmove " << chosenMove << std::endl;
	}

	std::string engine_info() {
		return "Scotland Yard Random Move Reference Engine";
	}

	void loop() {
		re_t re{ std::random_device{}() };
		distr_t distr{ 0, 0 };
		re.discard(1000000);

		std::string cmd{};
		std::string token{};
		std::optional<Position> pos{};

		do {
			if (!std::getline(std::cin, cmd)) {
				cmd = "quit";
			}

			std::istringstream is{ cmd };

			token.clear();
			is >> std::skipws >> token;

			if (token == "quit") {
			} else if (token == "position") {
				pos.reset();
				pos = Position{ is };
				if (is >> std::skipws >> token && token == "moves") {
					Move move{};
					while (is >> move) {
						pos = pos->do_move_precheck(move);
					}
				}
			} else if (token == "go") {
				if (!pos.has_value()) {
					std::cout << "No set position" << std::endl;
					continue;
				}
				go(*pos, is, re, distr);
			} else if (token == "newgame" || token == "ucinewgame") {
			} else if (token == "uci") {
				std::cout << "uciok" << std::endl;
			} else if (token == "isready") {
				std::cout << "readyok" << std::endl;
			} else {
				std::cout << "Unknown command: " << cmd << std::endl;
			}

		} while (token != "quit");
	}
}

int main() {
	std::cout << engine_info() << std::endl;

	loop();

	return 0;
}

namespace Resources {
	gsl::span<const std::array<std::uint8_t, 19701>, 406> distdata() {
		Exceptions::unimplemented();
	}
}

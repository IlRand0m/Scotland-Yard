#include "pch.h"

#include <chrono>
#include <ios>
#include <iosfwd>
#include <iostream>
#include <istream>
#include <optional>
#include <sstream>
#include <string>

#include "AdditionalState.h"
#include "Move.h"
#include "Position.h"
#include "Search.h"


namespace {
	static inline constexpr int RootDepth = 2;

	void go(const Position& pos, std::istream&, AdditionalState& state) {
		using tp = std::chrono::high_resolution_clock::time_point;
		const tp sT{ std::chrono::high_resolution_clock::now() };
		Move chosenMove{ Search::start_search(pos, RootDepth, state) };
		const tp eT{ std::chrono::high_resolution_clock::now() };
		std::cout << "info time "
			<< std::chrono::duration_cast<std::chrono::milliseconds>(eT - sT).count() + 1
			<< '\n'
			<< "bestmove "
			<< chosenMove
			<< std::endl;
	}

	std::string engine_info() {
		std::stringstream ss{};
		ss << "Scotland Yard Exhaustive Search Reference Engine at depth " << RootDepth;
		return ss.str();
	}

	void loop(AdditionalState& state) {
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
				break;
			} else if (token == "position") {
				pos.reset();
				pos = Position{ is };
				if (is >> std::skipws >> token && token == "moves") {
					Move move{};
					while (is >> move) {
						pos = pos->do_move_precheck(move);
					}
				}
			} else if (token == "posask") {
				pos = Position{ Position::AskUserTag{}, state.aux };
			} else if (token == "go") {
				if (!pos.has_value()) {
					std::cout << "No set position" << std::endl;
					continue;
				}
				go(*pos, is, state);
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

int __cdecl main() {
	std::cout << engine_info() << std::endl;

	AdditionalState state{};
	loop(state);

	return 0;
}

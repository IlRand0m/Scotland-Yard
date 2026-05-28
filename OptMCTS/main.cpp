#include "pch.h"

#include <cstdint>

#include <chrono>
#include <iostream>
#include <istream>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include <gsl/span>

#include "BestMoveSelectionPolicy.h"
#include "Evaluation.h"
#include "Exceptions.h"
#include "Move.h"
#include "MoveGen.h"
#include "Position.h"
#include "SearchTree.h"


namespace {
	std::optional<std::chrono::milliseconds> extract_time(std::istream& is) {
		std::string time{};
		is >> std::skipws >> time;
		if (not is or time != "time") {
			return std::nullopt;
		}
		std::chrono::milliseconds::rep ms{};
		is >> std::skipws >> ms;
		if (not is) {
			return std::nullopt;
		}
		return std::chrono::milliseconds{ ms };
	}

	void go_with_time(const Position& pos, std::chrono::steady_clock::time_point start, std::chrono::steady_clock::time_point end) {
		const std::vector<Move> moves{ MoveGen::moves(pos) };
		if (moves.empty()) {
			Exceptions::logic_error();
		}
		if (moves.size() == 1) {
			std::cout << "bestmove " << moves.front() << std::endl;
			return;
		}

		const bool doUpdatesDuringSearch{ end - start > std::chrono::seconds{ 30 } };
		std::chrono::steady_clock::time_point t{ std::chrono::steady_clock::now() + std::chrono::seconds{ 1 } };
		SearchTree st{ pos, moves };
		std::uint64_t samples{ 0 };
		while (++samples < moves.size() or std::chrono::steady_clock::now() < end) {
			st.single_explore();
			if (doUpdatesDuringSearch and std::chrono::steady_clock::now() >= t) {
				t = std::chrono::steady_clock::now() + std::chrono::seconds{ 1 };
				st.pv(samples, BestMoveSelectionPolicy::HighestChooseScore);
				st.pv(samples, BestMoveSelectionPolicy::HighestUpperBound);
				st.pv(samples, BestMoveSelectionPolicy::HighestLowerBound);
				st.pv(samples, BestMoveSelectionPolicy::HighestWinRate);
				st.pv(samples, BestMoveSelectionPolicy::MostExplored);
			}
		}
		st.pv(samples, BestMoveSelectionPolicy::HighestChooseScore);
		st.pv(samples, BestMoveSelectionPolicy::HighestUpperBound);
		st.pv(samples, BestMoveSelectionPolicy::HighestLowerBound);
		st.pv(samples, BestMoveSelectionPolicy::HighestWinRate);
		st.pv(samples, BestMoveSelectionPolicy::MostExplored);
		const Move bestmove{ st.get_best_move(BestMoveSelectionPolicy::HighestLowerBound) };

		std::cout << "bestmove " << bestmove << std::endl;
	}

	void go_no_time(const Position& pos) {
		constexpr unsigned Samples{ 1000000 };

		const std::vector<Move> moves{ MoveGen::moves(pos) };
		if (moves.empty()) {
			Exceptions::logic_error();
		}
		if (moves.size() == 1) {
			std::cout << "bestmove " << moves.front() << std::endl;
			return;
		}

		std::chrono::steady_clock::time_point t{ std::chrono::steady_clock::now() + std::chrono::seconds{ 1 } };
		SearchTree st{ pos, moves };
		for (unsigned i{ 0 }; i < Samples; ++i) {
			st.single_explore();
			if (std::chrono::steady_clock::now() >= t) {
				t = std::chrono::steady_clock::now() + std::chrono::seconds{ 1 };
				st.pv(i, BestMoveSelectionPolicy::HighestChooseScore);
				st.pv(i, BestMoveSelectionPolicy::HighestUpperBound);
				st.pv(i, BestMoveSelectionPolicy::HighestLowerBound);
				st.pv(i, BestMoveSelectionPolicy::HighestWinRate);
				st.pv(i, BestMoveSelectionPolicy::MostExplored);
			}
		}
		st.pv(Samples, BestMoveSelectionPolicy::HighestChooseScore);
		st.pv(Samples, BestMoveSelectionPolicy::HighestUpperBound);
		st.pv(Samples, BestMoveSelectionPolicy::HighestLowerBound);
		st.pv(Samples, BestMoveSelectionPolicy::HighestWinRate);
		st.pv(Samples, BestMoveSelectionPolicy::MostExplored);
		const Move bestmove{ st.get_best_move(BestMoveSelectionPolicy::HighestLowerBound) };

		std::cout << "bestmove " << bestmove << std::endl;
	}

	void go(const Position& pos, std::istream& is) {
		const std::chrono::steady_clock::time_point start{ std::chrono::steady_clock::now() };
		std::optional<std::chrono::milliseconds> time{ extract_time(is) };
		if (time.has_value()) {
			go_with_time(pos, start, start + *time);
		} else {
			go_no_time(pos);
		}
	}

	void loop() {
		EvaluationAuxiliary aux{};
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
					pos = Position{ Position::AskUserTag{}, aux };
				}
				if (!pos->is_finished()) {
					go(*pos, is);
				} else {
					Exceptions::wronginput();
				}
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
	std::cout << "Scotland Yard Strategic MCTS Reference Engine" << std::endl;

	loop();

	return 0;
}

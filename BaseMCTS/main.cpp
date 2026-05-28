#include "pch.h"

#include <cstdint>

#include <algorithm>
#include <array>
#include <chrono>
#include <execution>
#include <ios>
#include <iostream>
#include <istream>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include <gsl/span>

#include "AltPosHelper.h"
#include "AltPosIterator.h"
#include "ConditionCheck.h"
#include "Evaluation.h"
#include "Exceptions.h"
#include "Move.h"
#include "MoveGen.h"
#include "Position.h"
#include "State.h"


namespace {
	bool random_walk_result_fug(const Position& pos, EvaluationAuxiliary& re, bool invert);
	bool random_walk_result_det(const Position& pos, EvaluationAuxiliary& re, bool invert);

	bool random_walk_result_fug(const Position& pos, EvaluationAuxiliary& re, bool invert) {
		if (pos.is_finished()) {
			switch (pos.state()) {
			case State::FugEscaped:
			case State::NoMovesForAllDets:
				return invert ? false : true;
			case State::DetsCaughtFug:
			case State::NoMovesForFug:
				return invert ? true : false;
			default:
				Exceptions::logic_error();
			}
		}
		std::vector<Move> moves{ MoveGen::moves(pos) };
		check(not moves.empty(), __FILE__, __LINE__);
		std::uniform_int_distribution<std::size_t> distr{ 0, moves.size() - 1 };
		const Move move{ moves.at(distr(re.re)) };
		moves.clear();
		return random_walk_result_det(pos.do_move(move), re, not invert);
	}

	bool random_walk_result_det(const Position& pos, EvaluationAuxiliary& re, bool invert) {
		if (pos.is_finished()) {
			switch (pos.state()) {
			case State::FugEscaped:
			case State::NoMovesForAllDets:
				return invert ? true : false;
			case State::DetsCaughtFug:
			case State::NoMovesForFug:
				return invert ? false : true;
			default:
				Exceptions::logic_error();
			}
		}
		std::vector<Move> moves{ MoveGen::moves(pos) };
		check(not moves.empty(), __FILE__, __LINE__);
		std::uniform_int_distribution<std::size_t> distr{ 0, moves.size() - 1 };
		const Move move{ moves.at(distr(re.re)) };
		moves.clear();
		std::vector<std::uint8_t> altPositions{};
		for (const std::uint8_t altPosition : pos.alt_pos()) {
			altPositions.push_back(altPosition);
		}
		distr.param(decltype(distr)::param_type{ 0, altPositions.size() - 1 });
		const std::uint8_t chosenAltPos{ altPositions.at(distr(re.re)) };
		altPositions.clear();
		Position child{ pos.do_move(move) };
		child.clear_alt_pos();
		child.assume_f_pos(chosenAltPos);
		return random_walk_result_fug(child, re, not invert);
	}

	bool random_walk_result(const Position& pos, EvaluationAuxiliary& re) {
		if (pos.is_tf()) {
			std::vector<std::uint8_t> altPositions{};
			for (const std::uint8_t altPosition : pos.alt_pos()) {
				altPositions.push_back(altPosition);
			}
			std::uniform_int_distribution<std::size_t> distr{ 0, altPositions.size() - 1 };
			const std::uint8_t chosenAltPos{ altPositions.at(distr(re.re)) };
			altPositions.clear();
			Position child{ pos };
			child.clear_alt_pos();
			child.assume_f_pos(chosenAltPos);
			return random_walk_result_fug(child, re, false);
		}
		return random_walk_result_det(pos, re, false);
	}

	struct MoveScore {
	public:
		Move move = Move{ Move::NoneTag{} };
		std::uintmax_t score = 0;
	};

	constexpr bool operator<(const MoveScore& l, const MoveScore& r) noexcept {
		return l.score < r.score;
	}

	struct PosMoveScore {
	public:
		Position pos = Position{};
		Move move = Move{ Move::NoneTag{} };
		std::uintmax_t score = 0;
	};

	constexpr bool operator<(const PosMoveScore& l, const PosMoveScore& r) noexcept {
		return l.score < r.score;
	}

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

	void go_with_time(const Position& pos, const std::chrono::high_resolution_clock::time_point start, const std::chrono::high_resolution_clock::time_point end, EvaluationAuxiliary& re) {
		const std::vector<Move> moves{ MoveGen::moves(pos) };
		if (moves.empty()) {
			Exceptions::logic_error();
		}
		if (moves.size() == 1) {
			std::cout << "bestmove " << moves.front() << std::endl;
			return;
		}

		std::vector<PosMoveScore> scoredMoves{};
		scoredMoves.reserve(moves.size());
		for (Move move : moves) {
			scoredMoves.emplace_back(pos.do_move(move), move);
		}
		std::stringstream ss{};
		std::int64_t samples{ 0 };
		while (samples == 0 or std::chrono::high_resolution_clock::now() < end) {
			std::for_each(std::execution::seq, scoredMoves.begin(), scoredMoves.end(), [&] (PosMoveScore& movescore) {
				movescore.score += random_walk_result(movescore.pos, re) ? 1 : 0;
			});
			++samples;
		}
		ss << "info samples " << samples << '\n';
		std::sort(scoredMoves.begin(), scoredMoves.end());//minimum score means least wins for opponent
		std::size_t movenumber{ 0 };
		for (const PosMoveScore& ms : scoredMoves) {
			ss << "info movenumber " << ++movenumber << ' ' << ms.move << ' ' << (static_cast<double>(samples) - ms.score) / samples << '\n';
			if (movenumber >= 5) {
				break;
			}
		}
		ss << "info time " << std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now() - start).count() << '\n';
		const PosMoveScore& ms{ scoredMoves.front() };
		ss << "bestmove " << ms.move;
		std::cout << ss.rdbuf() << std::endl;
	}

	void go_no_time(const Position& pos, EvaluationAuxiliary& re) {
		constexpr unsigned Samples{ 1000 };

		const std::vector<Move> moves{ MoveGen::moves(pos) };
		if (moves.empty()) {
			Exceptions::logic_error();
		}
		if (moves.size() == 1) {
			std::cout << "bestmove " << moves.front() << std::endl;
			return;
		}

		std::vector<MoveScore> scoredMoves{};
		scoredMoves.reserve(moves.size());
		for (Move move : moves) {
			scoredMoves.emplace_back(move);
		}
		std::for_each(std::execution::seq, scoredMoves.begin(), scoredMoves.end(), [&] (MoveScore& movescore) {
			const Position child{ pos.do_move(movescore.move) };
			for (unsigned i{ 0 }; i < Samples; ++i) {
				movescore.score += random_walk_result(child, re) ? 1 : 0;
			}
		});
		std::sort(scoredMoves.begin(), scoredMoves.end());//minimum score means least wins for opponent
		std::size_t movenumber{ 0 };
		for (const MoveScore& ms : scoredMoves) {
			std::cout << "info movenumber " << ++movenumber << ' ' << ms.move << ' ' << (static_cast<double>(Samples) - ms.score) / Samples << '\n';
			if (movenumber >= 5) {
				break;
			}
		}
		const MoveScore& ms{ scoredMoves.front() };
		std::cout << "bestmove " << ms.move << std::endl;
	}

	void go(const Position& pos, std::istream& is, EvaluationAuxiliary& re) {
		const std::chrono::high_resolution_clock::time_point start{ std::chrono::high_resolution_clock::now() };
		std::optional<std::chrono::milliseconds> time{ extract_time(is) };
		if (time.has_value()) {
			go_with_time(pos, start, start + *time, re);
		} else {
			go_no_time(pos, re);
		}
	}

	void loop() {
		EvaluationAuxiliary re{};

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
					pos = Position{ Position::AskUserTag{}, re };
				}
				if (!pos->is_finished()) {
					go(*pos, is, re);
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
	std::cout << "Scotland Yard Base MCTS Reference Engine" << std::endl;

	loop();

	return 0;
}

namespace Resources {
	gsl::span<const std::array<std::uint8_t, 19701>, 406> distdata() {
		Exceptions::logic_error();
	}
}

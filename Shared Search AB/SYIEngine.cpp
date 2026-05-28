#include "pch.h"

#include "SYIEngine.h"

#include <cctype>
#include <cmath>
#include <cstdint>

#include <algorithm>
#include <iostream>
#include <istream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include <gsl/span>

#include "Engine.h"
#include "Info.h"
#include "Move.h"
#include "Option.h"
#include "OptionName.h"
#include "OptionsMap.h"
#include "Position.h"
#include "Score.h"
#include "SearchLimits.h"
#include "SyncIostream.h"
#include "Value.h"
#include "util.h"


namespace {
	std::vector<std::string_view> split(std::string_view string, std::string_view delimiter) {
		std::vector<std::string_view> res;

		if (string.empty())
			return res;

		size_t begin = 0;
		for (;;) {
			const size_t end = string.find(delimiter, begin);
			if (end == std::string::npos)
				break;

			res.emplace_back(string.substr(begin, end - begin));
			begin = end + delimiter.size();
		}

		res.emplace_back(string.substr(begin));

		return res;
	}

	bool is_whitespace(std::string_view str) {
		return std::all_of(str.begin(), str.end(), [] (char c) { return std::isspace(c); });
	}
}


SYIEngine::SYIEngine(gsl::span<const char* const> args) : cli{ args }, engine{ args.front() } {
	init_search_update_listeners();
}

void SYIEngine::loop() {
	std::string cmd{};

	for (const char* command : cli) {
		cmd += command;
		cmd += ' ';
	}

	std::string token{};

	do {
		if (not cli.any_args() and not std::getline(std::cin, cmd)) {
			cmd = "quit";
		}

		std::istringstream is{ cmd };

		token.clear();
		is >> std::skipws >> token;

		if (token == "quit" or token == "stop") {
			engine.stop();
		} else if (token == "setoption") {
			setoption(is);
		} else if (token == "go") {
			go(is);
		} else if (token == "position") {
			position(is);
		} else if (token == "posask") {
			posask();
		} else if (token == "move" or token == "moves") {
			moves(is);
		} else if (token == "newgame" or token == "ucinewgame") {
			engine.search_clear();
		} else if (token == "isready") {
			sync_cout << "readyok" << std::endl;
		} else if (token == "uci" or token == "syi") {
			sync_cout << "uciok" << std::endl;
		}
		
		else if (not token.empty() and token.front() != '#') {
			sync_cout << "Unknown command: " << cmd << std::endl;
		}
	} while (token != "quit" and not cli.any_args());
}

std::string SYIEngine::format_score(const Score& s) {
	std::stringstream ss{};
	ss << static_cast<Value>(s);
	return ss.str();
}

std::string SYIEngine::to_lower(std::string str) {
	util::tolower(str);
	return str;
}

std::string SYIEngine::to_wl(Value v) {
	if (v < -Values::Win or Values::Win < v) {
		return "0 0";
	}
	double val{ static_cast<double>(static_cast<std::int64_t>(v)) };
	val /= 10000;
	val = 1 / (1 + std::exp(-val));
	const std::int64_t wins{ std::llround(1000 * val) };
	const std::int64_t losses{ 1000 - wins };
	std::stringstream ss{};
	ss << wins << ' ' << losses;
	return ss.str();
}

Search::Limits SYIEngine::parse_limits(std::istream& is) {
	return Search::Limits{ is };
}

OptionsMap& SYIEngine::engine_options() {
	return engine.get_options();
}

void SYIEngine::print_info_string(std::string_view str) {
	bulk_sync_ostream bulk{ sync_cout.bulk() };
	for (std::string_view line : split(str, "\n")) {
		if (not is_whitespace(line)) {
			bulk << "info string " << line << '\n';
		}
	}
}

void SYIEngine::go(std::istringstream& is) {
	Search::Limits limits{ is };
	engine.go(limits);
}

void SYIEngine::position(std::istringstream& is) {
	Position pos{ is };

	std::string token{};
	is >> token;//consume 'moves' token

	if (token == "moves") {
		Move move{};
		while (is >> move) {
			pos = pos.do_move_precheck(move);
		}
	}

	engine.set_position(pos);
}

void SYIEngine::posask() {
	engine.posask();
}

void SYIEngine::moves(std::istringstream& is) {
	std::optional<Position> currentPosition{ engine.get_position() };

	if (not currentPosition.has_value()) {
		sync_cout << "no set position" << std::endl;
		return;
	}

	Position& pos{ *currentPosition };

	std::string token{};
	while (is >> std::skipws >> token) {
		Move move{};
		std::stringstream ss{ token };
		try {
			ss >> move;
		} catch (...) {
			sync_cout << "could not parse move " << token << std::endl;
			return;
		}
		try {
			pos = pos.do_move_precheck(move);
		} catch (...) {
			sync_cout << "could not make move " << token << " (might not be legal)" << std::endl;
			return;
		}
	}

	engine.set_position(pos);
}

void SYIEngine::setoption(std::istringstream& is) {
	engine.wait_for_search_finished();
	engine.get_options().setoption(is);
}

void SYIEngine::on_update_no_moves(const Search::InfoShort& info) {
	sync_cout << "info depth " << info.depth << " score " << format_score(info.score) << std::endl;
}

void SYIEngine::on_update_full(const Search::InfoFull& info, bool showWL) {
	std::stringstream ss;

	ss << "info";
	ss << " depth " << info.depth
		<< " seldepth " << info.selDepth
		<< " multipv " << info.multiPV
		<< " score " << format_score(info.score);

	if (showWL)
		ss << " wl " << info.wl;

	if (!info.bound.empty())
		ss << " " << info.bound;

	ss << " nodes " << info.nodes
		<< " nps " << info.nps
		<< " hashfull " << info.hashfull
		<< " time " << info.timeMs
		<< " pv " << info.pv;

	sync_cout << ss.str() << std::endl;
}

void SYIEngine::on_iter(const Search::InfoIteration& info) {
	std::stringstream ss;

	ss << "info";
	ss << " depth " << info.depth
		<< " currmove " << info.currmove
		<< " currmovenumber " << info.currmovenumber;

	sync_cout << ss.str() << std::endl;
}

void SYIEngine::on_bestmove(std::string_view bestmove, std::string_view ponder) {
	std::stringstream ss{};

	ss << "bestmove " << bestmove;
	if (not ponder.empty()) {
		ss << " ponder " << ponder;
	}

	std::cout << ss.rdbuf() << std::endl;
}

void SYIEngine::init_search_update_listeners() {
	engine.set_on_iter([] (const Search::InfoIteration& i) { on_iter(i); });
	engine.set_on_update_no_moves([] (const Search::InfoShort& i) { on_update_no_moves(i); });
	engine.set_on_update_full([this] (const Search::InfoFull& i) { on_update_full(i, static_cast<BooleanOption&>(engine.get_options()[OptionName::ShowWL])); });
	engine.set_on_bestmove([] (std::string_view bm, std::string_view p) { on_bestmove(bm, p); });
}

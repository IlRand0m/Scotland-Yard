#pragma once
#include <iosfwd>
#include <string>
#include <string_view>

#include <gsl/span>

#include "CommandLine.h"
#include "Engine.h"


class OptionsMap;
class Score;
class Value;
namespace Search {
	class Limits;
	struct InfoShort;
	struct InfoFull;
	struct InfoIteration;
}


class SYIEngine {
public:
	SYIEngine(gsl::span<const char* const> args);

	void loop();

	static std::string format_score(const Score& s);
	static std::string to_lower(std::string str);
	static std::string to_wl(Value v);

	static Search::Limits parse_limits(std::istream& is);

	OptionsMap& engine_options();

private:
	static void print_info_string(std::string_view str);

	void go(std::istringstream& is);
	void position(std::istringstream& is);
	void posask();
	void moves(std::istringstream& is);
	void setoption(std::istringstream& is);

	static void on_update_no_moves(const Search::InfoShort& info);
	static void on_update_full(const Search::InfoFull& info, bool showWL);
	static void on_iter(const Search::InfoIteration& info);
	static void on_bestmove(std::string_view bestmove, std::string_view ponder);

	void init_search_update_listeners();

	CommandLine cli;
	Engine engine;
};


#pragma once
#include <filesystem>
#include <optional>
#include <string>

#include "Board.h"
#include "Evaluation.h"
#include "OptionsMap.h"
#include "Position.h"
#include "SearchManager.h"
#include "ThreadPool.h"
#include "TranspositionTable.h"


class Move;
namespace Search {
	class Limits;
}


class Engine {
public:
	Engine(std::optional<std::filesystem::path> path = std::nullopt) noexcept(false);

	Engine() = delete;
	Engine(const Engine&) = delete;
	Engine(Engine&&) = delete;
	Engine& operator=(const Engine&) = delete;
	Engine& operator=(Engine&&) = delete;

	~Engine() noexcept(false);

	// non blocking call to start searching
	void go(const Search::Limits& limits);
	// non blocking call to stop searching
	void stop();

	// blocking call to wait for search to finish
	void wait_for_search_finished();
	// set a new position
	void set_position(const Position& npos);
	// get the current position
	std::optional<Position> get_position() const;
	// ask for a new starting position
	void posask();


	// modifiers

	void resize_threads();
	void set_tt_size(std::size_t mb);
	void search_clear();

	void set_on_update_no_moves(Search::SearchManager::UpdateShort&& f);
	void set_on_update_full(Search::SearchManager::UpdateFull&& f);
	void set_on_iter(Search::SearchManager::UpdateIter&& f);
	void set_on_bestmove(Search::SearchManager::UpdateBestmove&& f);


	// utility functions

	void trace_eval() const;

	const OptionsMap& get_options() const;
	OptionsMap& get_options();

	int get_hashfull(int maxAge = 0) const;

	std::string pos_string() const;

private:
	std::filesystem::path binaryDirectory;

	std::optional<Position> pos;
	Board board;
	Evaluation eval;
	OptionsMap options;
	ThreadPool threads;
	TranspositionTable tt;

	Search::SearchManager::UpdateContext updateContext;
};

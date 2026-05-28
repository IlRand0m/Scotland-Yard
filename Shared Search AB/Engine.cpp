#include "pch.h"

#include "Engine.h"

#include <cstdint>

#include <filesystem>
#include <limits>
#include <memory>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <thread>
#include <utility>

#include "Option.h"
#include "OptionName.h"
#include "OptionsMap.h"
#include "Position.h"
#include "SearchLimits.h"
#include "SearchManager.h"
#include "SyncIostream.h"
#include "Thread.h"
#include "Worker.h"


Engine::Engine(std::optional<std::filesystem::path> path) noexcept(false) :
	binaryDirectory{ path.has_value() ? *path : "" },
	eval{ board }
{
	options[OptionName::Threads] = IntegralRangeOption{ 4, 1, std::thread::hardware_concurrency(), [this] (const IntegralRangeOption&) {
		resize_threads();
	} };
	options[OptionName::MultiPV] = IntegralRangeOption{ 1, 1, std::numeric_limits<std::uint16_t>::max() };
	options[OptionName::Hash] = IntegralRangeOption{ 4096, 16, 33554432, [this] (const IntegralRangeOption& o) {
		set_tt_size(static_cast<std::size_t>(static_cast<std::int64_t>(o)));
	} };
	options[OptionName::ShowWL] = BooleanOption{ true };

	resize_threads();
}

Engine::~Engine() noexcept(false) {
	wait_for_search_finished();
}

void Engine::go(const Search::Limits& limits) {
	if (not pos.has_value()) {
		posask();
	}

	threads.start_thinking(*pos, limits);
}

void Engine::stop() {
	threads.set_stopflag();
}

void Engine::wait_for_search_finished() {
	threads.main_thread()->wait_for_search_finished();
}

void Engine::set_position(const Position& npos) {
	pos = npos;
}

std::optional<Position> Engine::get_position() const {
	return pos;
}

void Engine::posask() {
	pos = Position{ Position::AskUserTag{}, threads.main_thread()->worker->evalAux };
}

void Engine::resize_threads() {
	threads.wait_for_search_finished();
	threads.set({ eval, options, threads, tt }, updateContext);

	// Reallocate the hash with the new threadpool size
	set_tt_size(static_cast<std::size_t>(static_cast<std::int64_t>(static_cast<IntegralRangeOption&>(options[OptionName::Hash]))));
}

void Engine::set_tt_size(std::size_t mb) {
	wait_for_search_finished();
	tt.resize(mb, threads);
}

void Engine::search_clear() {
	wait_for_search_finished();

	tt.clear(threads);
	threads.clear();
}

void Engine::set_on_update_no_moves(Search::SearchManager::UpdateShort&& f) { updateContext.onUpdateNoMoves = std::move(f); }

void Engine::set_on_update_full(Search::SearchManager::UpdateFull&& f) { updateContext.onUpdateFull = std::move(f); }

void Engine::set_on_iter(Search::SearchManager::UpdateIter&& f) { updateContext.onIter = std::move(f); }

void Engine::set_on_bestmove(Search::SearchManager::UpdateBestmove&& f) { updateContext.onBestmove = std::move(f); }

void Engine::trace_eval() const { sync_cout << "not implemented yet" << std::endl; }

const OptionsMap& Engine::get_options() const { return options; }

OptionsMap& Engine::get_options() { return options; }

int Engine::get_hashfull(int maxAge) const { return tt.hashfull(maxAge); }

std::string Engine::pos_string() const {
	if (not pos.has_value()) {
		return "";
	}
	std::stringstream ss{};
	ss << *pos;
	return ss.str();
}

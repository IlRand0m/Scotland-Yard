#pragma once
#include <filesystem>
#include <memory>
#include <vector>


class CheckedPosition;
struct Move;


class Competitor {
public:
	explicit Competitor(const std::filesystem::path& engine);
	~Competitor() noexcept;

	void uci_new_game();
	void position(const CheckedPosition& pos, const std::vector<Move>& moves);
	Move go(std::chrono::milliseconds time);

private:
	class CompetitorImpl;

	std::unique_ptr<CompetitorImpl> impl;
};

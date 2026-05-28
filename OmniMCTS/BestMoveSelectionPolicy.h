#pragma once
#include <iosfwd>


enum class BestMoveSelectionPolicy {
	HighestChooseScore,
	HighestLowerBound,
	HighestUpperBound,
	HighestWinRate,
	MostExplored
};

std::ostream& operator<<(std::ostream& os, BestMoveSelectionPolicy policy);

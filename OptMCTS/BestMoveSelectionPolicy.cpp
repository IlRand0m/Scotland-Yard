#include "pch.h"

#include "BestMoveSelectionPolicy.h"

#include <ostream>


std::ostream& operator<<(std::ostream& os, BestMoveSelectionPolicy policy) {
	switch (policy) {
	case BestMoveSelectionPolicy::HighestChooseScore:
		os << "HighestChooseScore";
		break;
	case BestMoveSelectionPolicy::HighestLowerBound:
		os << "HighestLowerBound";
		break;
	case BestMoveSelectionPolicy::HighestUpperBound:
		os << "HighestUpperBound";
		break;
	case BestMoveSelectionPolicy::HighestWinRate:
		os << "HighestWinRate";
		break;
	case BestMoveSelectionPolicy::MostExplored:
		os << "MostExplored";
		break;
	default:
		os << "Unknown";
		break;
	}
	return os;
}

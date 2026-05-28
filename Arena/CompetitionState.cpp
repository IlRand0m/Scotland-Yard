#include "pch.h"
#include "CompetitionState.h"

#include <iosfwd>
#include <ostream>

#include "MatchResult.h"


CompetitionState operator-(const CompetitionState& cs) {
	return { cs.matches, cs.matches - cs.wins, cs.lossesAsDet, cs.winsAsDet, cs.lossesAsFug, cs.winsAsFug };
}

std::ostream& operator<<(std::ostream& os, const CompetitionState& cs) {
	os << static_cast<double>(cs.wins) / cs.matches;
	return os;
}

void CompetitionState::update_pos(MatchResult mr) {
	switch (mr) {
	case MatchResult::Ongoing:
		__debugbreak();
		break;
	case MatchResult::FugEscaped:
		++wins;
		++winsAsFug;
		break;
	case MatchResult::DetNoMoves:
		++wins;
		++winsAsFug;
		break;
	case MatchResult::DetCaughtFug:
		++lossesAsFug;
		break;
	case MatchResult::FugNoMoves:
		++lossesAsFug;
		break;
	default:
		__debugbreak();
		break;
	}
	++matches;
}

void CompetitionState::update_neg(MatchResult mr) {
	switch (mr) {
	case MatchResult::Ongoing:
		__debugbreak();
		break;
	case MatchResult::FugEscaped:
		++lossesAsDet;
		break;
	case MatchResult::DetNoMoves:
		++lossesAsDet;
		break;
	case MatchResult::DetCaughtFug:
		++wins;
		++winsAsDet;
		break;
	case MatchResult::FugNoMoves:
		++wins;
		++winsAsDet;
		break;
	default:
		__debugbreak();
		break;
	}
	++matches;
}

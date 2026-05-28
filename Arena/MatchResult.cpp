#include "pch.h"
#include "MatchResult.h"

MatchResult operator-(MatchResult mr) noexcept {
	switch (mr) {
	case MatchResult::FugEscaped:
		return MatchResult::DetCaughtFug;
	case MatchResult::DetNoMoves:
		return MatchResult::FugNoMoves;
	case MatchResult::DetCaughtFug:
		return MatchResult::FugEscaped;
	case MatchResult::FugNoMoves:
		return MatchResult::DetNoMoves;
	default:
		break;
	}
	return mr;
}

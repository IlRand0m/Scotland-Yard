#pragma once
#include <cstdint>
#include <iosfwd>
#include "MatchResult.h"

class CompetitionState {
public:
	void update_pos(MatchResult mr);
	void update_neg(MatchResult mr);

	std::uintmax_t matches = 0;
	std::uintmax_t wins = 0;
	std::uintmax_t winsAsFug = 0;
	std::uintmax_t lossesAsFug = 0;
	std::uintmax_t winsAsDet = 0;
	std::uintmax_t lossesAsDet = 0;
};

CompetitionState operator-(const CompetitionState& cs);
std::ostream& operator<<(std::ostream& os, const CompetitionState& cs);

#pragma once
#include "TimeTypes.h"


class OptionsMap;
namespace Search {
	class Limits;
}


// The TimeManagement class computes the optimal time to think depending on
// the maximum available time, the game move number, and other parameters.
class TimeManagement {
public:
	void init(Search::Limits& limits);

	Duration optimum() const;
	Duration maximum() const;
	Duration elapsed_time() const;

private:
	TimePoint startTime = {};
	Duration optimumTime = {};
	Duration maximumTime = {};
};

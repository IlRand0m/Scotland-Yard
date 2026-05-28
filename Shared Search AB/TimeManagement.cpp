#include "pch.h"

#include "TimeManagement.h"

#include <chrono>

#include "SearchLimits.h"
#include "TimeTypes.h"


void TimeManagement::init(Search::Limits& limits) {
	startTime = limits.m_start;
	maximumTime = limits.m_maxtime;
}

Duration TimeManagement::optimum() const {
	return optimumTime;
}

Duration TimeManagement::maximum() const {
	return maximumTime;
}

Duration TimeManagement::elapsed_time() const {
	return std::chrono::duration_cast<Duration>(std::chrono::steady_clock::now() - startTime);
}

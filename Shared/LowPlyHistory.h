#pragma once
#include "ButterflyHistory.h"

#include <array>


static inline constexpr std::size_t LowPlyHistoryDepth = 4;
using LowPlyHistory = std::array<ButterflyHistory, LowPlyHistoryDepth>;

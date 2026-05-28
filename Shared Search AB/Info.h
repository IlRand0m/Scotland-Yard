#pragma once
#include <string_view>

#include "Move.h"
#include "Score.h"


namespace Search {
	struct InfoShort {
		int   depth;
		Score score;
	};

	struct InfoFull : InfoShort {
		int              selDepth;
		std::size_t           multiPV;
		std::string_view wl;
		std::string_view bound;
		std::size_t           timeMs;
		std::size_t           nodes;
		std::size_t           nps;
		std::string_view pv;
		int              hashfull;
	};

	struct InfoIteration {
		int         depth;
		Move        currmove;
		std::size_t currmovenumber;
	};
}

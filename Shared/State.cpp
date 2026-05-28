#include "pch.h"

#include "State.h"

#include <ostream>


std::ostream& operator<<(std::ostream& os, State s) {
	switch (s) {
	case State::None:
		os << "None";
		break;
	case State::Ongoing:
		os << "Ongoing";
		break;
	case State::FugEscaped:
		os << "FugEscaped";
		break;
	case State::DetsCaughtFug:
		os << "DetsCaughtFug";
		break;
	case State::NoMovesForFug:
		os << "NoMovesForFug";
		break;
	case State::NoMovesForAllDets:
		os << "NoMovesForAllDets";
		break;
	default:
		os << "<Unknown>(" << +std::to_underlying(s) << ')';
		break;
	}
	return os;
}

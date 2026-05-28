#pragma once
#include <iosfwd>


enum class OptionName {
	Threads,
	MultiPV,
	Hash,
	ShowWL
};

std::istream& operator>>(std::istream& is, OptionName& name);

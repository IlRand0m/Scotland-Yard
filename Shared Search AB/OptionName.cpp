#include "pch.h"

#include "OptionName.h"

#include <istream>
#include <string>

#include "Exceptions.h"
#include "util.h"


std::istream& operator>>(std::istream& is, OptionName& name) {
	std::string token{};
	is >> token;
	util::tolower(token);
	if (token == "threads") {
		name = OptionName::Threads;
	} else if (token == "multipv") {
		name = OptionName::MultiPV;
	} else if (token == "hash") {
		name = OptionName::Hash;
	} else if (token == "showwl") {
		name = OptionName::ShowWL;
	} else {
		Exceptions::wronginput();
	}
	return is;
}

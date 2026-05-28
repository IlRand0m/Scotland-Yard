#include "pch.h"

#include "OptionsMap.h"

#include <exception>
#include <sstream>
#include <utility>

#include "Option.h"
#include "OptionName.h"
#include "SyncIostream.h"


OptionsMap::OptionsMap() noexcept {
	for (Option& opt : options) {
		opt.parent = this;
	}
}

OptionsMap::~OptionsMap() noexcept = default;

void OptionsMap::setoption(std::istringstream& is) {
	OptionName name{};

	try {
		is >> name;
	} catch (const std::exception&) {
		sync_cout << "No such option" << std::endl;
		return;
	}

	is >> (*this)[name];
}

Option OptionsMap::operator[](OptionName name) const {
	return options.at(std::to_underlying(name));
}

Option& OptionsMap::operator[](OptionName name) {
	return options.at(std::to_underlying(name));
}

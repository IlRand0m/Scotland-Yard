#pragma once
#include <array>
#include <iosfwd>

#include "Option.h"


enum class OptionName;


class OptionsMap {
public:
	OptionsMap() noexcept;
	OptionsMap(const OptionsMap&) = delete;
	OptionsMap(OptionsMap&&) = delete;
	OptionsMap& operator=(const OptionsMap&) = delete;
	OptionsMap& operator=(OptionsMap&&) = delete;
	~OptionsMap() noexcept;

	void setoption(std::istringstream& is);

	Option  operator[](OptionName name) const;
	Option& operator[](OptionName name);

private:
	std::array<Option, 4> options;//size must be amount of values in OptionName enum!
};

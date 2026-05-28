#include "pch.h"

#include "EngineInfo.h"

#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>


extern const char* EngineName;


std::string engine_info() {
	using namespace std::string_view_literals;
	constexpr std::string_view months{ "Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec"sv };

	std::stringstream ss{};
	std::stringstream date{ __DATE__ };
	std::string month{};
	std::string day{};
	std::string year{};

	ss << EngineName;

	date >> month >> day >> year;

	ss << std::setfill('0') << std::setw(2) << day << '-' << std::setw(2) << (1 + months.find(month) / 4) << '-' << year.substr(2);

	return ss.str();
}

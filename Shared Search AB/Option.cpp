#include "pch.h"

#include "Option.h"

#include <cstdint>

#include <algorithm>
#include <istream>
#include <variant>

#include "Exceptions.h"


BooleanOption::BooleanOption(OnChange onChange) noexcept : on_change{ onChange }, val{ false } {}

BooleanOption::BooleanOption(bool val, OnChange onChange) : on_change{ onChange }, val{ val } {}

BooleanOption::operator bool() const noexcept { return val; }

IntegralRangeOption::IntegralRangeOption(OnChange onChange) noexcept : on_change{ onChange }, val{ 0 }, min{ 0 }, max{ 0 } {}

IntegralRangeOption::IntegralRangeOption(std::int64_t val, std::int64_t min, std::int64_t max, OnChange onChange) : on_change{ onChange }, val{ val }, min{ min }, max{ max } {}

IntegralRangeOption::operator std::int64_t() const noexcept { return val; }

Option::Option() noexcept : parent{ nullptr }, variant{} {}

Option& Option::operator=(BooleanOption opt) {
	variant = opt;
	return *this;
}

Option& Option::operator=(IntegralRangeOption opt) {
	variant = opt;
	return *this;
}

Option::operator BooleanOption& () {
	if (std::holds_alternative<BooleanOption>(variant)) {
		return std::get<BooleanOption>(variant);
	} else {
		Exceptions::bad_variant_access();
	}
}

Option::operator IntegralRangeOption& () {
	if (std::holds_alternative<IntegralRangeOption>(variant)) {
		return std::get<IntegralRangeOption>(variant);
	} else {
		Exceptions::bad_variant_access();
	}
}

Option::operator BooleanOption() const {
	if (std::holds_alternative<BooleanOption>(variant)) {
		return std::get<BooleanOption>(variant);
	} else {
		Exceptions::bad_variant_access();
	}
}

Option::operator IntegralRangeOption() const {
	if (std::holds_alternative<IntegralRangeOption>(variant)) {
		return std::get<IntegralRangeOption>(variant);
	} else {
		Exceptions::bad_variant_access();
	}
}

Option::operator bool() const {
	if (std::holds_alternative<BooleanOption>(variant)) {
		return std::get<BooleanOption>(variant);
	} else {
		Exceptions::bad_variant_access();
	}
}

Option::operator std::int64_t() const {
	if (std::holds_alternative<IntegralRangeOption>(variant)) {
		return std::get<IntegralRangeOption>(variant);
	} else {
		Exceptions::bad_variant_access();
	}
}

std::istream& operator>>(std::istream& is, BooleanOption& opt) {
	is >> opt.val;
	if (opt.on_change) {
		opt.on_change(opt);
	}
	return is;
}

std::istream& operator>>(std::istream& is, IntegralRangeOption& opt) {
	is >> opt.val;
	opt.val = std::clamp(opt.val, opt.min, opt.max);
	if (opt.on_change) {
		opt.on_change(opt);
	}
	return is;
}

std::istream& operator>>(std::istream& is, Option& opt) {
	if (std::holds_alternative<BooleanOption>(opt.variant)) {
		is >> std::get<BooleanOption>(opt.variant);
	} else if (std::holds_alternative<IntegralRangeOption>(opt.variant)) {
		is >> std::get<IntegralRangeOption>(opt.variant);
	}
	return is;
}

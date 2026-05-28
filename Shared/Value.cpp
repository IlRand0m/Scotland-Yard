#include "pch.h"

#include "Value.h"

#include <cstdint>

#include <iosfwd>
#include <ostream>


void Value::clear() noexcept {
	m_value = 0;
}

std::ostream& operator<<(std::ostream& os, Value v) {
	const std::int64_t val{ static_cast<std::int64_t>(v) };
	if (val < ValueConstants::KnownWin && val > -ValueConstants::KnownWin) {
		os << val;
		return os;
	}
	if (val <= ValueConstants::Win && val >= ValueConstants::KnownWin) {
		os << '#' << ValueConstants::Win - val;
		return os;
	}
	if (val >= -ValueConstants::Win && val <= -ValueConstants::KnownWin) {
		os << "#-" << val + ValueConstants::Win;
		return os;
	}
	if (val == ValueConstants::Infinite) {
		os << "Inf";
		return os;
	}
	if (val == -ValueConstants::Infinite) {
		os << "-Inf";
		return os;
	}
	if (val == ValueConstants::None) {
		os << "None";
		return os;
	}
	os << "Unk" << val;
	return os;
}

#pragma once
#include <cstdint>

#include <bit>
#include <iosfwd>
#include <limits>

#include "OmegaException.h"
#include "util.h"


namespace ValueConstants {
	static inline constexpr std::int64_t Zero{ 0 };
	static inline constexpr std::int64_t Win{ (std::numeric_limits<std::int64_t>::max() / 2) - 1 };
	static inline constexpr std::int64_t KnownWin{ Win - 100i64 };
	static inline constexpr std::int64_t Infinite{ Win + 1i64 };
	static inline constexpr std::int64_t None{ std::numeric_limits<std::int64_t>::min() };

	static_assert(Infinite <= std::numeric_limits<std::int64_t>::max() / 2);
	static_assert(Infinite + Infinite > Infinite);
	static_assert(Infinite + Infinite <= std::numeric_limits<std::int64_t>::max());
}

//this is essentially an unaligned int64
//now with saturating add/sub/mul to +-ValueConstants::Infinite
//other expressions may go beyond that value! (div never can)
#pragma pack(push)
#pragma pack(1)
class alignas(1) Value {
public:
	Value() noexcept = default;
	constexpr Value(const Value&) noexcept = default;
	constexpr Value(Value&&) noexcept = default;
	Value& operator=(const Value&) noexcept = default;
	Value& operator=(Value&&) noexcept = default;
	~Value() noexcept = default;

	/*implicit*/ constexpr Value(std::int64_t v) noexcept : m_value{ v } {}
	constexpr Value& operator=(std::int64_t v) noexcept {
		m_value = std::bit_cast<decltype(m_value)>(v);
		return *this;
	}
	explicit constexpr operator std::int64_t() const noexcept {
		return m_value;
	}
	explicit constexpr operator std::int32_t() const noexcept {
		return util::narrow<std::int32_t>(static_cast<std::int64_t>(*this));
	}

	constexpr Value& operator+=(Value o) noexcept {
		return *this += static_cast<std::int64_t>(o);
	}
	constexpr Value& operator+=(std::int64_t o) noexcept {
		if (o > ValueConstants::Infinite || o < -ValueConstants::Infinite) {
			return *this = ValueConstants::None;
		}
		if (o < 0) {
			return *this -= -o;
		}
		const std::int64_t now{ static_cast<std::int64_t>(*this) };
		if (now > ValueConstants::Infinite || now < -ValueConstants::Infinite) {
			return *this;
		}
		//now + o <= Inf
		//o <= Inf - now
		const std::int64_t maxO{ ValueConstants::Infinite - now };
		if (o > maxO) {
			return *this = ValueConstants::Infinite;
		}
		return *this = (now + o);
	}
	constexpr Value& operator-=(Value o) noexcept {
		return *this -= static_cast<std::int64_t>(o);
	}
	constexpr Value& operator-=(std::int64_t o) noexcept {
		if (o > ValueConstants::Infinite || o < -ValueConstants::Infinite) {
			return *this = ValueConstants::None;
		}
		if (o < 0) {
			return *this += -o;
		}
		const std::int64_t now{ static_cast<std::int64_t>(*this) };
		if (now > ValueConstants::Infinite || now < -ValueConstants::Infinite) {
			return *this;
		}
		//now - o >= -Inf
		//now - o + Inf >= 0
		//now + Inf >= o
		//o <= now + Inf
		const std::int64_t maxO{ ValueConstants::Infinite + now };
		if (o > maxO) {
			return *this = -ValueConstants::Infinite;
		}
		return *this = (now - o);
	}
	constexpr Value& operator*=(Value o) noexcept {
		return *this *= static_cast<std::int64_t>(o);
	}
	constexpr Value& operator*=(std::int64_t o) noexcept {
		if (o > ValueConstants::Infinite || o < -ValueConstants::Infinite) {
			return *this = ValueConstants::None;
		}
		const std::int64_t now{ static_cast<std::int64_t>(*this) };
		if (now > ValueConstants::Infinite || now < -ValueConstants::Infinite) {
			return *this;
		}
		//-Inf <= now*o <= Inf
		//-Inf / |now| <= o <= Inf / |now|
		//|o| <= Inf / |now|
		const std::int64_t maxO{ now == 0 ? ValueConstants::Infinite : ValueConstants::Infinite / (now < 0 ? -now : now) };
		if (o > maxO) {
			*this = now < 0 ? -ValueConstants::Infinite : ValueConstants::Infinite;
		}
		if (o < -maxO) {
			*this = now < 0 ? ValueConstants::Infinite : -ValueConstants::Infinite;
		}
		return *this = (now * o);
	}
	constexpr Value& operator/=(Value o) noexcept {
		return *this /= static_cast<std::int64_t>(o);
	}
	constexpr Value& operator/=(std::int64_t o) noexcept {
		if (o > ValueConstants::Infinite || o < -ValueConstants::Infinite) {
			return *this = ValueConstants::None;
		}
		const std::int64_t now{ static_cast<std::int64_t>(*this) };
		if (now > ValueConstants::Infinite || now < -ValueConstants::Infinite) {
			return *this;
		}
		return *this = (now / o);
	}

	constexpr Value& operator<<=(std::uint8_t o) noexcept {
		return *this = (static_cast<std::int64_t>(*this) << o);
	}
	constexpr Value& operator>>=(std::uint8_t o) noexcept {
		return *this = (static_cast<std::int64_t>(*this) >> o);
	}
	constexpr Value& operator&=(Value o) noexcept {
		return *this &= static_cast<std::int64_t>(o);
	}
	constexpr Value& operator&=(std::int64_t o) noexcept {
		return *this = (static_cast<std::int64_t>(*this) & o);
	}
	constexpr Value& operator|=(Value o) noexcept {
		return *this |= static_cast<std::int64_t>(o);
	}
	constexpr Value& operator|=(std::int64_t o) noexcept {
		return *this = (static_cast<std::int64_t>(*this) | o);
	}
	constexpr Value& operator^=(Value o) noexcept {
		return *this ^= static_cast<std::int64_t>(o);
	}
	constexpr Value& operator^=(std::int64_t o) noexcept {
		return *this = (static_cast<std::int64_t>(*this) ^ o);
	}

	constexpr Value& operator++() noexcept {
		return *this = (static_cast<std::int64_t>(*this) + 1);
	}
	constexpr Value operator++(int) &noexcept {
		const Value tmp{ *this };
		++*this;
		return tmp;
	}
	constexpr Value& operator--() noexcept {
		return *this = (static_cast<std::int64_t>(*this) - 1);
	}
	constexpr Value operator--(int) &noexcept {
		const Value tmp{ *this };
		--*this;
		return tmp;
	}

	void clear() noexcept;

	friend std::ostream& operator<<(std::ostream& os, Value v);
	friend constexpr bool is_valid(Value val) noexcept;
	friend constexpr bool is_win(Value val);
	friend constexpr bool is_loss(Value val);

private:
	std::int64_t m_value;
};
#pragma pack(pop)

constexpr Value operator+(Value v) noexcept {
	return v;
}
constexpr Value operator-(Value v) noexcept {
	return Value{ -static_cast<std::int64_t>(v) };
}
constexpr Value operator+(Value l, Value r) noexcept {
	return l += r;
}
constexpr Value operator+(std::int64_t l, Value r) noexcept {
	return Value{ l } + r;
}
constexpr Value operator+(Value l, std::int64_t r) noexcept {
	return l + Value{ r };
}
constexpr Value operator-(Value l, Value r) noexcept {
	return l -= r;
}
constexpr Value operator-(std::int64_t l, Value r) noexcept {
	return Value{ l } - r;
}
constexpr Value operator-(Value l, std::int64_t r) noexcept {
	return l - Value{ r };
}
constexpr Value operator*(Value l, Value r) noexcept {
	return l *= r;
}
constexpr Value operator*(std::int64_t l, Value r) noexcept {
	return Value{ l } *r;
}
constexpr Value operator*(Value l, std::int64_t r) noexcept {
	return l * Value{ r };
}
constexpr Value operator/(Value l, Value r) noexcept {
	return l /= r;
}
constexpr Value operator/(std::int64_t l, Value r) noexcept {
	return Value{ l } / r;
}
constexpr Value operator/(Value l, std::int64_t r) noexcept {
	return l / Value{ r };
}

constexpr Value operator<<(Value l, std::uint8_t r) noexcept {
	return l <<= r;
}
constexpr Value operator>>(Value l, std::uint8_t r) noexcept {
	return l >>= r;
}
constexpr Value operator&(Value l, Value r) noexcept {
	return l &= r;
}
constexpr Value operator&(std::int64_t l, Value r) noexcept {
	return Value{ l } &r;
}
constexpr Value operator&(Value l, std::int64_t r) noexcept {
	return l & Value{ r };
}
constexpr Value operator|(Value l, Value r) noexcept {
	return l |= r;
}
constexpr Value operator|(std::int64_t l, Value r) noexcept {
	return Value{ l } | r;
}
constexpr Value operator|(Value l, std::int64_t r) noexcept {
	return l | Value{ r };
}
constexpr Value operator^(Value l, Value r) noexcept {
	return l ^= r;
}
constexpr Value operator^(std::int64_t l, Value r) noexcept {
	return Value{ l } ^ r;
}
constexpr Value operator^(Value l, std::int64_t r) noexcept {
	return l ^ Value{ r };
}

constexpr bool operator==(Value l, Value r) noexcept {
	return static_cast<std::int64_t>(l) == static_cast<std::int64_t>(r);
}
constexpr bool operator==(std::int64_t l, Value r) noexcept {
	return Value{ l } == r;
}
constexpr bool operator==(Value l, std::int64_t r) noexcept {
	return l == Value{ r };
}
constexpr bool operator!=(Value l, Value r) noexcept {
	return !(l == r);
}
constexpr bool operator!=(std::int64_t l, Value r) noexcept {
	return !(l == r);
}
constexpr bool operator!=(Value l, std::int64_t r) noexcept {
	return !(l == r);
}
constexpr bool operator<(Value l, Value r) noexcept {
	return static_cast<std::int64_t>(l) < static_cast<std::int64_t>(r);
}
constexpr bool operator<(std::int64_t l, Value r) noexcept {
	return Value{ l } < r;
}
constexpr bool operator<(Value l, std::int64_t r) noexcept {
	return l < Value{ r };
}
constexpr bool operator>(Value l, Value r) noexcept {
	return r < l;
}
constexpr bool operator>(std::int64_t l, Value r) noexcept {
	return Value{ l } > r;
}
constexpr bool operator>(Value l, std::int64_t r) noexcept {
	return l > Value{ r };
}
constexpr bool operator<=(Value l, Value r) noexcept {
	return !(l > r);
}
constexpr bool operator<=(std::int64_t l, Value r) noexcept {
	return Value{ l } <= r;
}
constexpr bool operator<=(Value l, std::int64_t r) noexcept {
	return l <= Value{ r };
}
constexpr bool operator>=(Value l, Value r) noexcept {
	return !(l < r);
}
constexpr bool operator>=(std::int64_t l, Value r) noexcept {
	return Value{ l } >= r;
}
constexpr bool operator>=(Value l, std::int64_t r) noexcept {
	return l >= Value{ r };
}

constexpr Value abs(Value v) noexcept {
	return Value{ static_cast<std::int64_t>(v) < 0 ? -static_cast<std::int64_t>(v) : static_cast<std::int64_t>(v) };
}

std::ostream& operator<<(std::ostream& os, Value v);

namespace Values {
	static inline constexpr Value Zero{ ValueConstants::Zero };
	static inline constexpr Value Win{ ValueConstants::Win };
	static inline constexpr Value KnownWin{ ValueConstants::KnownWin };
	static inline constexpr Value Infinite{ ValueConstants::Infinite };
	static inline constexpr Value None{ ValueConstants::None };
}

constexpr bool is_valid(Value val) noexcept {
	return -Values::Infinite < val and val < Values::Infinite;
}

constexpr bool is_win(Value val) {
	if (not is_valid(val)) {
		throw OmegaException{ "", val };
	}
	return val >= Values::KnownWin;
}

constexpr bool is_loss(Value val) {
	if (not is_valid(val)) {
		throw OmegaException{ "", val };
	}
	return val <= -Values::KnownWin;
}

constexpr bool is_decisive(Value value) {
	return is_win(value) or is_loss(value);
}

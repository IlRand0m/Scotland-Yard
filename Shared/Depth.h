#pragma once
#include <utility>


class Depth {
public:
	constexpr Depth() noexcept = default;
	constexpr Depth(const Depth&) noexcept = default;
	constexpr Depth(Depth&&) noexcept = default;
	constexpr Depth& operator=(const Depth&) noexcept = default;
	constexpr Depth& operator=(Depth&&) noexcept = default;
	constexpr ~Depth() noexcept = default;

	constexpr /*implicit*/ Depth(int v) noexcept : v{ v } {}
	constexpr /*implicit*/ operator int() const noexcept { return v; }

	constexpr Depth& operator++() noexcept { ++v; return *this; }
	constexpr Depth& operator--() noexcept { --v; return *this; }
	constexpr Depth operator++(int) noexcept { const Depth r{ *this }; v++; return r; }
	constexpr Depth operator--(int) noexcept { const Depth r{ *this }; v--; return r; }

	constexpr Depth& operator+=(Depth r) noexcept { v += r.v; return *this; }
	constexpr Depth& operator-=(Depth r) noexcept { v -= r.v; return *this; }
	constexpr Depth& operator*=(Depth r) noexcept { v *= r.v; return *this; }
	constexpr Depth& operator/=(Depth r) noexcept { v /= r.v; return *this; }

	friend constexpr Depth operator+(Depth l) noexcept;
	friend constexpr Depth operator-(Depth l) noexcept;
	friend constexpr Depth operator+(Depth l, Depth r) noexcept;
	friend constexpr Depth operator-(Depth l, Depth r) noexcept;
	friend constexpr Depth operator*(Depth l, Depth r) noexcept;
	friend constexpr Depth operator/(Depth l, Depth r) noexcept;

	template <std::integral T>
	friend constexpr bool operator==(Depth l, T r) noexcept;
	template <std::integral T>
	friend constexpr bool operator==(T l, Depth r) noexcept;
	template <std::integral T>
	friend constexpr bool operator!=(Depth l, T r) noexcept;
	template <std::integral T>
	friend constexpr bool operator!=(T l, Depth r) noexcept;
	template <std::integral T>
	friend constexpr bool operator<(Depth l, T r) noexcept;
	template <std::integral T>
	friend constexpr bool operator<(T l, Depth r) noexcept;
	template <std::integral T>
	friend constexpr bool operator>(Depth l, T r) noexcept;
	template <std::integral T>
	friend constexpr bool operator>(T l, Depth r) noexcept;
	template <std::integral T>
	friend constexpr bool operator<=(Depth l, T r) noexcept;
	template <std::integral T>
	friend constexpr bool operator<=(T l, Depth r) noexcept;
	template <std::integral T>
	friend constexpr bool operator>=(Depth l, T r) noexcept;
	template <std::integral T>
	friend constexpr bool operator>=(T l, Depth r) noexcept;

	friend constexpr bool operator==(Depth l, Depth r) noexcept;
	friend constexpr bool operator!=(Depth l, Depth r) noexcept;
	friend constexpr bool operator<(Depth l, Depth r) noexcept;
	friend constexpr bool operator>(Depth l, Depth r) noexcept;
	friend constexpr bool operator<=(Depth l, Depth r) noexcept;
	friend constexpr bool operator>=(Depth l, Depth r) noexcept;

private:
	int v = 0;
};

constexpr Depth operator+(Depth l) noexcept {
	return Depth{ +l.v };
}

constexpr Depth operator-(Depth l) noexcept {
	return Depth{ -l.v };
}

constexpr Depth operator+(Depth l, Depth r) noexcept {
	return l += r;
}

constexpr Depth operator-(Depth l, Depth r) noexcept {
	return l -= r;
}

constexpr Depth operator*(Depth l, Depth r) noexcept {
	return l *= r;
}

constexpr Depth operator/(Depth l, Depth r) noexcept {
	return l /= r;
}

template <std::integral T>
constexpr bool operator==(Depth l, T r) noexcept {
	return l.v == r;
}

template <std::integral T>
constexpr bool operator==(T l, Depth r) noexcept {
	return l == r.v;
}

template <std::integral T>
constexpr bool operator!=(Depth l, T r) noexcept {
	return l.v != r;
}

template <std::integral T>
constexpr bool operator!=(T l, Depth r) noexcept {
	return l != r.v;
}

template <std::integral T>
constexpr bool operator<(Depth l, T r) noexcept {
	return l.v < r;
}

template <std::integral T>
constexpr bool operator<(T l, Depth r) noexcept {
	return l < r.v;
}

template <std::integral T>
constexpr bool operator>(Depth l, T r) noexcept {
	return l.v > r;
}

template <std::integral T>
constexpr bool operator>(T l, Depth r) noexcept {
	return l > r.v;
}

template <std::integral T>
constexpr bool operator<=(Depth l, T r) noexcept {
	return l.v <= r;
}

template <std::integral T>
constexpr bool operator<=(T l, Depth r) noexcept {
	return l <= r.v;
}

template <std::integral T>
constexpr bool operator>=(Depth l, T r) noexcept {
	return std::cmp_greater_equal(l.v, r);
}

template <std::integral T>
constexpr bool operator>=(T l, Depth r) noexcept {
	return l >= r.v;
}

constexpr bool operator==(Depth l, Depth r) noexcept {
	return l.v == r.v;
}

constexpr bool operator!=(Depth l, Depth r) noexcept {
	return l.v != r.v;
}

constexpr bool operator<(Depth l, Depth r) noexcept {
	return l.v < r.v;
}

constexpr bool operator>(Depth l, Depth r) noexcept {
	return l.v > r.v;
}

constexpr bool operator<=(Depth l, Depth r) noexcept {
	return l.v <= r.v;
}

constexpr bool operator>=(Depth l, Depth r) noexcept {
	return l.v >= r.v;
}

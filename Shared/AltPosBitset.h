#pragma once
#include <cstdint>

#include <array>
#include <set>


class AltPosBitset {
public:
	AltPosBitset() noexcept = default;
	AltPosBitset(const AltPosBitset&) noexcept = default;
	AltPosBitset(AltPosBitset&&) noexcept = default;
	AltPosBitset& operator=(const AltPosBitset&) noexcept = default;
	AltPosBitset& operator=(AltPosBitset&&) noexcept = default;
	~AltPosBitset() noexcept = default;

	void set(unsigned idx) noexcept;
	void clear(unsigned idx) noexcept;
	bool get(unsigned idx) const noexcept;
	unsigned extract_first() noexcept;
	unsigned extract_next(unsigned lastExtracted) noexcept;
	void gather(const std::array<std::uint8_t, 200>& source) noexcept;
	unsigned count() const noexcept;

	void clear() noexcept;

	void ask_alt_pos(const std::set<std::uint8_t>& alreadyUsed);//implemented in Position.cpp
	void write_alt_pos(const std::set<std::uint8_t>& exclude);//implemented in Position.cpp

	friend bool operator==(const AltPosBitset& l, const AltPosBitset& r) noexcept;

private:
	std::array<std::uint8_t, 25> m_arr;
};

bool operator==(const AltPosBitset& l, const AltPosBitset& r) noexcept;

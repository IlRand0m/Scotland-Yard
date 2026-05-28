#pragma once
#ifdef POSITION_ALTERNATIVES
#include <cstdint>
#include <iterator>

class AltPosHelper;

class AltPosIterator {
public:
	using iterator_category = std::input_iterator_tag;
	using difference_type = void;
	using value_type = std::uint8_t;
	using pointer = void;
	using reference = void;

	AltPosIterator() = delete;
	AltPosIterator(const AltPosIterator&) noexcept;
	AltPosIterator(AltPosIterator&&) noexcept;
	AltPosIterator& operator=(const AltPosIterator&) = delete;
	AltPosIterator& operator=(AltPosIterator&&) = delete;
	~AltPosIterator() noexcept;

	AltPosIterator(AltPosHelper& pos, unsigned idx) noexcept;

	AltPosIterator& operator++() noexcept;
	std::uint8_t operator*() const noexcept;
	bool operator!=(const AltPosIterator& o) const noexcept;

private:
	AltPosHelper& m_helper;
	unsigned m_idx;
};
#endif

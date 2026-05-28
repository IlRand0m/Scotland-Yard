#pragma once
#ifdef POSITION_ALTERNATIVES
#include <cstdint>

#include <array>

class Evaluation;
class Position;
class AltPosIterator;


class AltPosOrdered {
public:
	friend class Iterator;

	class Iterator {
	public:
		Iterator() noexcept;
		Iterator(const Iterator&) noexcept;
		Iterator(Iterator&&) noexcept;
		Iterator& operator=(const Iterator&) noexcept;
		Iterator& operator=(Iterator&&) noexcept;
		~Iterator() noexcept;
		explicit Iterator(AltPosOrdered* ptr) noexcept;

		bool operator!=(const Iterator&) const noexcept;

		std::uint8_t operator*() const noexcept;

		void operator++() noexcept;
	private:
		AltPosOrdered* m_ptr = { nullptr };
	};

	AltPosOrdered() = delete;
	AltPosOrdered(const AltPosOrdered&) = delete;
	AltPosOrdered(AltPosOrdered&&) = delete;
	AltPosOrdered& operator=(const AltPosOrdered&) = delete;
	AltPosOrdered& operator=(AltPosOrdered&&) = delete;
	~AltPosOrdered() noexcept;

	AltPosOrdered(const Evaluation& eval, const Position& pos, std::uint8_t actualPos, std::uint8_t ttPos, AltPosIterator begin, AltPosIterator end) noexcept;

	Iterator begin() noexcept;

	Iterator end() noexcept;

private:
	const Evaluation& eval;
	const Position& m_pos;
	std::uint8_t m_ttPos = 255;
	std::uint8_t m_endIdx = 0;
	std::array<std::uint8_t, 199> m_apos = {};
};
#endif

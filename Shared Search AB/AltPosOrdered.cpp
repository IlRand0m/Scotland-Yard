#include "pch.h"

#include "AltPosOrdered.h"

#ifdef POSITION_ALTERNATIVES
#include <cstdint>

#include <algorithm>
#include <array>
#include <iterator>

#include "AltPosIterator.h"
#include "Evaluation.h"


namespace {
	[[maybe_unused]] bool alt_pos_compare_inv(const Evaluation& eval, std::uint8_t l, std::uint8_t r, const Position& pos, std::uint8_t ttPos) noexcept {
		if (l == r) {
			return false;
		}
		if (l == ttPos) {
			return false;
		}
		if (r == ttPos) {
			return true;
		}
		return eval.dist_under_fpos(pos, l) > eval.dist_under_fpos(pos, r);
	}

	[[maybe_unused]] bool alt_pos_compare(const Evaluation& eval, std::uint8_t l, std::uint8_t r, const Position& pos) noexcept {
		return eval.dist_under_fpos(pos, l) < eval.dist_under_fpos(pos, r);
	}
}

AltPosOrdered::Iterator::Iterator() noexcept = default;
AltPosOrdered::Iterator::Iterator(const Iterator&) noexcept = default;
AltPosOrdered::Iterator::Iterator(Iterator&&) noexcept = default;
AltPosOrdered::Iterator& AltPosOrdered::Iterator::operator=(const Iterator&) noexcept = default;
AltPosOrdered::Iterator& AltPosOrdered::Iterator::operator=(Iterator&&) noexcept = default;
AltPosOrdered::Iterator::~Iterator() noexcept = default;
AltPosOrdered::~AltPosOrdered() noexcept = default;

AltPosOrdered::Iterator::Iterator(AltPosOrdered* ptr) noexcept : m_ptr{ ptr } {}

bool AltPosOrdered::Iterator::operator!=(const Iterator&) const noexcept {
	return m_ptr->m_endIdx != 0;
}

std::uint8_t AltPosOrdered::Iterator::operator*() const noexcept {
	return m_ptr->m_apos.front();
}

void AltPosOrdered::Iterator::operator++() noexcept {
	std::array<std::uint8_t, 199>& cont{ m_ptr->m_apos };
	if (m_ptr->m_endIdx > 1) {
		std::pop_heap(cont.begin(), std::next(cont.begin(), m_ptr->m_endIdx),
					  [&] (std::uint8_t l, std::uint8_t r) noexcept {
						  return alt_pos_compare_inv(m_ptr->eval, l, r, m_ptr->m_pos, m_ptr->m_ttPos);
					  });
	}
	--(m_ptr->m_endIdx);
}

AltPosOrdered::AltPosOrdered(const Evaluation& eval, const Position& pos, std::uint8_t actualPos, std::uint8_t ttPos, AltPosIterator begin, AltPosIterator end) noexcept : eval{ eval }, m_pos{ pos }, m_ttPos{ ttPos } {
	for (; begin != end; ++begin) {
		const std::uint8_t altPos{ *begin };
		if (altPos == actualPos) {
			continue;
		}
		m_apos.at(m_endIdx++) = altPos;
	}
	if (m_endIdx > 1) {
		std::make_heap(m_apos.begin(), std::next(m_apos.begin(), m_endIdx),
					   [&] (std::uint8_t l, std::uint8_t r) noexcept {
						   return alt_pos_compare_inv(this->eval, l, r, m_pos, m_ttPos);
					   });
	}
}

AltPosOrdered::Iterator AltPosOrdered::begin() noexcept {
	return Iterator{ this };
}

AltPosOrdered::Iterator AltPosOrdered::end() noexcept {
	return {};
}
#endif

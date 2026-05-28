#include "pch.h"
#include "AltPosIterator.h"

#ifdef POSITION_ALTERNATIVES
#include <cstdint>

#include "AltPosHelper.h"
#include "util.h"
#include "AltPosBitset.h"


AltPosIterator::AltPosIterator(const AltPosIterator&) noexcept = default;
AltPosIterator::AltPosIterator(AltPosIterator&&) noexcept = default;
AltPosIterator::~AltPosIterator() noexcept = default;


AltPosIterator::AltPosIterator(AltPosHelper& pos, unsigned idx) noexcept : m_helper{ pos }, m_idx{ idx } {}

AltPosIterator& AltPosIterator::operator++() noexcept {
	m_idx = m_helper.m_pos.extract_next(m_idx);
	return *this;
}

std::uint8_t AltPosIterator::operator*() const noexcept {
	return static_cast<std::uint8_t>(m_idx);
}

bool AltPosIterator::operator!=(const AltPosIterator& o) const noexcept {
	return m_idx != o.m_idx;
}
#endif

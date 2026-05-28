#include "pch.h"

#include "AltPosHelper.h"

#ifdef POSITION_ALTERNATIVES
#include "AltPosBitset.h"
#include "AltPosIterator.h"
#include "Position.h"


AltPosHelper::~AltPosHelper() noexcept = default;

AltPosHelper::AltPosHelper(const Position& pos) noexcept : m_pos{ pos.m_altPosBitset } {
	m_pos.set(pos.m_fPos);
}

AltPosHelper::AltPosHelper(const AltPosBitset& pos) noexcept : m_pos{ pos } {}

AltPosIterator AltPosHelper::begin() noexcept {
	return { *this, m_pos.extract_first() };
}

AltPosIterator AltPosHelper::end() noexcept {
	return { *this, 199 };
}
#endif

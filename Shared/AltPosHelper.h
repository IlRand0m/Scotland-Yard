#pragma once
#ifdef POSITION_ALTERNATIVES
#include "AltPosBitset.h"

class Position;
class AltPosIterator;


class AltPosHelper {
public:
	AltPosHelper() = delete;
	AltPosHelper(const AltPosHelper&) = delete;
	AltPosHelper(AltPosHelper&&) = delete;
	AltPosHelper& operator=(const AltPosHelper&) = delete;
	AltPosHelper& operator=(AltPosHelper&&) = delete;
	~AltPosHelper() noexcept;
	explicit AltPosHelper(const Position& pos) noexcept;
	explicit AltPosHelper(const AltPosBitset& pos) noexcept;

	AltPosIterator begin() noexcept;
	AltPosIterator end() noexcept;

	friend class AltPosIterator;

private:
	AltPosBitset m_pos;
};
#endif

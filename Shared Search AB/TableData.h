#pragma once
#if !defined(TT_SINGLE) && !defined(TT_DUAL)
#error "Table type was not defined"
#endif

#include <cstdint>

#include "Bound.h"
#include "Move.h"
#include "Value.h"


class TableData {
public:
#ifdef TT_SINGLE
	Value m_value;
#endif
#ifdef TT_DUAL
	Value m_atLeast;
	Value m_atMost;
#endif
	Value m_eval;
	Move m_move;
#ifdef TT_SINGLE
	std::int8_t m_depth;
	Bound m_bound;
#endif
#ifdef TT_DUAL
	std::int8_t m_depthAtLeast;
	std::int8_t m_depthAtMost;
#endif
	bool is_pv;
};

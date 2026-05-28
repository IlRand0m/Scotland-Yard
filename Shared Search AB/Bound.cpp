#include "pch.h"

#include "Bound.h"

#include <utility>


Bound operator&(Bound l, Bound r) noexcept {
	return static_cast<Bound>(std::to_underlying(l) & std::to_underlying(r));
}

Bound operator|(Bound l, Bound r) noexcept {
	return static_cast<Bound>(std::to_underlying(l) | std::to_underlying(r));
}

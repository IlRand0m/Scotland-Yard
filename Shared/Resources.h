#pragma once
#include <cstdint>

#include <array>

#include <gsl/span>


namespace Resources {
	gsl::span<const std::array<std::uint8_t, 19701>, 406> distdata();
}

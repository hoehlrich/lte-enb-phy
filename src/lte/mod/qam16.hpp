#pragma once

#include <cstdint>
#include <span>

#include "lte/common/types.hpp"

namespace lte {

// 16QAM modulation mapper, 36.211 7.1.3
// Precondition: bits.size() = 4 * out.size(), and every bit is 0 or 1
void qam16_map(std::span<const std::uint8_t> bits, std::span<lte::cf32> out);

}  // namespace lte

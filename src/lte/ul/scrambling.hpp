#pragma once

#include <cstdint>
#include <span>

namespace lte {

// Scrambles bits in place for uplink as defined in 36.211 5.3.1
// Precondition: n_subframe <= 9
// Precondition: cell_id <= 503
// Precondition: bits.size() <= 3456 (864 REs x r bits (16QAM))
// Precondition; bits[x] <= 1 for x = 0..bits.size() - 1
void ul_scramble(std::uint32_t n_subframe, std::uint32_t cell_id, std::uint16_t rnti,
                 std::span<std::uint8_t> bits);

}  // namespace lte

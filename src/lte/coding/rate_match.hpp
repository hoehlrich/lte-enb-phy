#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace lte {

// Rate matching, 36.212 5.1.4.1
// Writes the sequence of bits for transmission into out
// Precondition: in is [d0, d1, d2] back to back
//   K = in.size() / 3 - 4 is valid by 36.212 Table 5.1.3-3
// Precondition: filler < K
// Precondition: rv in {0, 1, 2, 3}
// Precondition: in[i] <= 1 for i = 0..(in.size() - 1)
void rate_match(std::span<const std::uint8_t> in, std::size_t filler, std::size_t rv,
                std::span<std::uint8_t> out);

}  // namespace lte

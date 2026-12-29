#pragma once

#include <cstdint>
#include <span>

namespace lte {

// Turbo encoder, 36.212 5.1.3.2.1
// Writes the three streams back to back, K + 4 bits each (the last 4 are tail bits):
//   out = [d0_0 ... d0_{K+3}, d1_0 ... d1_{K+3}, d2_0 ... d2_{K+3}]
// Filler positions in d0 and d1 are written as 0
// Precondition: out.size() == 3 * (in.size() + 4)
// Precondition: in.size() is a valid block size K, 36.212 5.1.3-3
// Precondition. in[i] <= 1 for i = 0..(in.size() - 1)
void turbo_encode(std::span<const std::uint8_t> in, std::span<std::uint8_t> out);

}  // namespace lte

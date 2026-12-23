#include "lte/ul/scrambling.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "lte/common/contract.hpp"
#include "lte/seq/gold.hpp"

namespace {

constexpr std::size_t kMaxScrambleBits = 3456;  // 864 REs × 4 bits (16QAM)

}

void lte::ul_scramble(std::uint32_t n_subframe, std::uint32_t cell_id, std::uint16_t rnti,
                      std::span<std::uint8_t> bits) {
    LTE_EXPECTS(n_subframe <= 9);
    LTE_EXPECTS(cell_id <= 503);
    LTE_EXPECTS(bits.size() <= kMaxScrambleBits);

    // From the parameters generate a gold sequence
    std::array<std::uint8_t, kMaxScrambleBits> c;
    const std::uint32_t cinit = rnti * (1 << 14) + n_subframe * (1 << 9) + cell_id;  // q = 0
    gen_gold(cinit, std::span(c).first(bits.size()));

    for (size_t i = 0; i < bits.size(); ++i) {
        LTE_EXPECTS(bits[i] <= 1);
        bits[i] = bits[i] ^ c[i];
    }
}

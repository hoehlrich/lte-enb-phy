#include "lte/seq/gold.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#include "lte/common/contract.hpp"

namespace {

constexpr std::size_t kNC = 1600;

// Bit positions in a state word: bit k holds x(n + k)
constexpr int kOffset0 = 0;
constexpr int kOffset1 = 1;
constexpr int kOffset2 = 2;
constexpr int kOffset3 = 3;
constexpr int kNewBit = 30;  // where x(n + 31) lands after the shift

// 36.211 7.2 defines how the first m-sequence (x1) updates
constexpr std::uint32_t step_x1(std::uint32_t state) {
    std::uint32_t new_bit = (state >> kOffset3 ^ state >> kOffset0) & 1;
    return state >> 1 | (new_bit << kNewBit);
}

// 36.211 7.2 defines how the second m-sequence (x2) updates
constexpr std::uint32_t step_x2(std::uint32_t state) {
    std::uint32_t new_bit =
        (state >> kOffset3 ^ state >> kOffset2 ^ state >> kOffset1 ^ state >> kOffset0) & 1;
    return state >> 1 | (new_bit << kNewBit);
}

void step(std::uint32_t &x1, std::uint32_t &x2) {
    x1 = step_x1(x1);
    x2 = step_x2(x2);
}

}  // namespace

void lte::gen_gold(std::uint32_t cinit, std::span<std::uint8_t> seq) {
    LTE_EXPECTS(cinit < 1u << 31);

    std::uint32_t x1 = 1;
    std::uint32_t x2 = cinit;

    // Run silently N_c times
    for (std::size_t i = 0; i < kNC; ++i) step(x1, x2);

    for (std::size_t i = 0; i < seq.size(); ++i) {
        seq[i] = (x1 ^ x2) & 1;
        step(x1, x2);
    }
}

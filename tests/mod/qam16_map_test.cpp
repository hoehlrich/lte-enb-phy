#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "golden/compare.hpp"
#include "golden/golden.hpp"
#include "lte/common/types.hpp"
#include "lte/mod/qam16.hpp"

namespace {

// All 16 four-bit patterns back to back: symbol k carries the value k, first bit most significant.
std::vector<std::uint8_t> all_patterns() {
    std::vector<std::uint8_t> bits;
    for (unsigned k = 0; k < 16; ++k) {
        for (int shift = 3; shift >= 0; --shift) {
            bits.push_back(static_cast<std::uint8_t>((k >> shift) & 1U));
        }
    }
    return bits;
}

std::vector<lte::cf32> map(std::span<const std::uint8_t> bits) {
    std::vector<lte::cf32> out(bits.size() / 4);
    lte::qam16_map(bits, out);
    return out;
}

}  // namespace

TEST(Qam16, MatchesLteSymbolModulate) {
    const auto bits = golden::load<std::uint8_t>("mod/16qam_bits");
    const auto ref = golden::load<lte::cf32>("mod/16qam_symbols");
    ASSERT_EQ(bits.data.size(), 4 * ref.data.size());

    EXPECT_TRUE(golden::near(map(bits.data), ref.data, 1e-5));
}

TEST(Qam16, SixteenDistinctPoints) {
    const auto points = map(all_patterns());
    for (std::size_t a = 0; a < points.size(); ++a) {
        for (std::size_t b = a + 1; b < points.size(); ++b) {
            EXPECT_GT(std::abs(points[a] - points[b]), 0.1F) << "patterns " << a << " and " << b;
        }
    }
}

// The 1/sqrt(10) scale makes the average symbol energy 1, the same as QPSK.
TEST(Qam16, UnitAverageEnergy) {
    float energy = 0.0F;
    for (const auto &point : map(all_patterns())) {
        energy += std::norm(point);
    }
    EXPECT_NEAR(energy / 16.0F, 1.0F, 1e-5F);
}

// Nothing outside the output span is written.
TEST(Qam16, WritesOnlyInsideSpan) {
    const std::vector<std::uint8_t> bits(8, 0);
    const lte::cf32 untouched{9.0F, 9.0F};
    std::vector<lte::cf32> buf(4, untouched);
    lte::qam16_map(bits, std::span(buf).subspan(1, 2));
    EXPECT_EQ(buf.front(), untouched);
    EXPECT_EQ(buf.back(), untouched);
}

// Contracts. Any LTE_EXPECTS message passes, so the condition can be written any way.

TEST(Qam16DeathTest, TooFewBitsAborts) {
    const std::vector<std::uint8_t> bits(7, 0);
    std::vector<lte::cf32> out(2);
    EXPECT_DEATH(lte::qam16_map(bits, out), "contract violated");
}

TEST(Qam16DeathTest, TooManyBitsAborts) {
    const std::vector<std::uint8_t> bits(9, 0);
    std::vector<lte::cf32> out(2);
    EXPECT_DEATH(lte::qam16_map(bits, out), "contract violated");
}

TEST(Qam16DeathTest, NonBinaryInputAborts) {
    std::vector<std::uint8_t> bits(4, 0);
    bits[2] = 2;
    std::vector<lte::cf32> out(1);
    EXPECT_DEATH(lte::qam16_map(bits, out), "contract violated");
}

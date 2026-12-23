#include "lte/seq/gold.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <tuple>
#include <vector>

#include <gtest/gtest.h>

#include "golden/compare.hpp"
#include "golden/golden.hpp"

namespace {

// The seeds and lengths gen_gold.m writes.
constexpr std::uint32_t kCinits[] = {1U, 5U, 42U, 1U << 30, 0x7FFFFFFFU};
constexpr std::size_t kLengths[] = {1, 32, 33, 1728, 10000};

// Prefilled with 0xAA: not 0 or 1, so a bit the generator never writes shows up.
std::vector<std::uint8_t> gold(std::uint32_t cinit, std::size_t n) {
    std::vector<std::uint8_t> seq(n, 0xAA);
    lte::gen_gold(cinit, seq);
    return seq;
}

// ---------------------------------------------------------------------------------------------
// Golden vectors against ltePRBS (gen_gold.m).

class GoldGolden : public ::testing::TestWithParam<std::tuple<std::uint32_t, std::size_t>> {};

TEST_P(GoldGolden, MatchesLtePrbs) {
    const auto [cinit, n] = GetParam();
    const auto want = golden::load<std::uint8_t>("seq/gold_cinit" + std::to_string(cinit) + "_n" +
                                                 std::to_string(n));

    // MATLAB stores large seeds as floating point (1.073741824E+9), so read them as double.
    ASSERT_EQ(want.config.at("c_init").get<double>(), static_cast<double>(cinit));
    ASSERT_EQ(want.config.at("length").get<std::size_t>(), n);
    ASSERT_EQ(want.data.size(), n);

    EXPECT_TRUE(golden::exact(gold(cinit, n), want.data));
}

INSTANTIATE_TEST_SUITE_P(Gold, GoldGolden,
                         ::testing::Combine(::testing::ValuesIn(kCinits),
                                            ::testing::ValuesIn(kLengths)),
                         [](const auto &param_info) {
                             return "cinit" + std::to_string(std::get<0>(param_info.param)) + "_n" +
                                    std::to_string(std::get<1>(param_info.param));
                         });

// ---------------------------------------------------------------------------------------------
// Properties. No MATLAB needed.

// A shorter request is the start of a longer one.
TEST(GoldProperty, ShorterOutputIsPrefixOfLonger) {
    const auto full = gold(12345, 300);
    for (std::size_t n : {0U, 1U, 7U, 31U, 32U, 63U, 64U, 65U, 299U}) {
        SCOPED_TRACE(::testing::Message() << "n = " << n);
        EXPECT_TRUE(golden::exact(gold(12345, n), std::span(full).first(n)));
    }
}

// Nothing outside the span is written.
TEST(GoldProperty, WritesOnlyInsideSpan) {
    for (std::size_t n : {0U, 1U, 31U, 32U, 33U, 100U}) {
        std::vector<std::uint8_t> buf(n + 16, 0xAA);
        lte::gen_gold(5, std::span(buf).subspan(8, n));
        SCOPED_TRACE(::testing::Message() << "n = " << n);
        EXPECT_EQ(std::count(buf.begin(), buf.begin() + 8, 0xAA), 8);
        EXPECT_EQ(std::count(buf.end() - 8, buf.end(), 0xAA), 8);
    }
}

// The generator is linear in x2's seed, and x1 is the same for every call. So for any seeds a, b:
// c(a) ^ c(b) ^ c(a ^ b) == c(0). Checks seeds the golden vectors don't cover.
TEST(GoldProperty, LinearInSeed) {
    constexpr std::size_t n = 500;
    const auto zero = gold(0, n);
    constexpr std::tuple<std::uint32_t, std::uint32_t> kPairs[] = {
        {1U, 2U}, {999524U, 1001060U}, {0x12345678U, 0x2AAAAAAAU}, {1U << 30, 3U}};
    for (const auto &[a, b] : kPairs) {
        const auto ca = gold(a, n);
        const auto cb = gold(b, n);
        auto mix = gold(a ^ b, n);
        for (std::size_t i = 0; i < n; ++i) {
            mix[i] = static_cast<std::uint8_t>(mix[i] ^ ca[i] ^ cb[i]);
        }
        SCOPED_TRACE(::testing::Message() << "a = " << a << ", b = " << b);
        EXPECT_TRUE(golden::exact(mix, zero));
    }
}

// ---------------------------------------------------------------------------------------------
// Contract: c_init is a 31-bit value.

TEST(GoldDeathTest, CinitWiderThan31BitsAborts) {
    std::vector<std::uint8_t> seq(8);
    EXPECT_DEATH(lte::gen_gold(0x80000000U, seq), "cinit");
}

}  // namespace

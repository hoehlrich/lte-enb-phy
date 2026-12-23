#include "lte/ul/scrambling.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <random>
#include <span>
#include <string>
#include <tuple>
#include <vector>

#include <gtest/gtest.h>

#include "golden/compare.hpp"
#include "golden/golden.hpp"

namespace {

// The grid gen_scramble.m writes.
constexpr std::uint32_t kSubframes[] = {0, 3, 9};
constexpr std::uint32_t kCellIds[] = {0, 100, 503};
constexpr std::uint16_t kRntis[] = {1, 61, 65523};
constexpr std::size_t kLength = 1728;

std::vector<std::uint8_t> random_bits(std::size_t n, std::uint32_t seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> coin(0, 1);
    std::vector<std::uint8_t> bits(n);
    for (auto &b : bits) {
        b = static_cast<std::uint8_t>(coin(rng));
    }
    return bits;
}

// ul_scramble works in place, so this takes a copy and returns it scrambled.
std::vector<std::uint8_t> scrambled(std::uint32_t sf, std::uint32_t cell, std::uint16_t rnti,
                                    std::vector<std::uint8_t> bits) {
    lte::ul_scramble(sf, cell, rnti, bits);
    return bits;
}

// ---------------------------------------------------------------------------------------------
// Golden vectors against lteULScramble (gen_scramble.m).

class ScrambleGolden
    : public ::testing::TestWithParam<std::tuple<std::uint32_t, std::uint32_t, std::uint16_t>> {};

TEST_P(ScrambleGolden, MatchesLteUlScramble) {
    const auto [sf, cell, rnti] = GetParam();
    const std::string base = "ul/scramble_sf" + std::to_string(sf) + "_cell" +
                             std::to_string(cell) + "_rnti" + std::to_string(rnti) + "_n" +
                             std::to_string(kLength);
    const auto in = golden::load<std::uint8_t>(base + "_in");
    const auto want = golden::load<std::uint8_t>(base + "_out");

    ASSERT_EQ(want.config.at("nsubframe").get<std::uint32_t>(), sf);
    ASSERT_EQ(want.config.at("cellid").get<std::uint32_t>(), cell);
    ASSERT_EQ(want.config.at("rnti").get<std::uint16_t>(), rnti);
    ASSERT_EQ(in.data.size(), kLength);
    ASSERT_EQ(want.data.size(), kLength);

    EXPECT_TRUE(golden::exact(scrambled(sf, cell, rnti, in.data), want.data));
}

INSTANTIATE_TEST_SUITE_P(Ul, ScrambleGolden,
                         ::testing::Combine(::testing::ValuesIn(kSubframes),
                                            ::testing::ValuesIn(kCellIds),
                                            ::testing::ValuesIn(kRntis)),
                         [](const auto &param_info) {
                             return "sf" + std::to_string(std::get<0>(param_info.param)) + "_cell" +
                                    std::to_string(std::get<1>(param_info.param)) + "_rnti" +
                                    std::to_string(std::get<2>(param_info.param));
                         });

// ---------------------------------------------------------------------------------------------
// Properties. No MATLAB needed.

// XOR with the same sequence twice gives the input back.
TEST(ScrambleProperty, ScramblingTwiceRestoresInput) {
    for (std::size_t n : {0U, 1U, 33U, 1728U}) {
        const auto bits = random_bits(n, 7);
        SCOPED_TRACE(::testing::Message() << "n = " << n);
        EXPECT_TRUE(golden::exact(scrambled(4, 17, 200, scrambled(4, 17, 200, bits)), bits));
    }
}

// The sequence doesn't depend on the data or on how many bits there are.
TEST(ScrambleProperty, ShorterInputGivesPrefix) {
    const auto bits = random_bits(300, 3);
    const auto full = scrambled(2, 5, 9, bits);
    for (std::size_t n : {1U, 31U, 32U, 65U, 299U}) {
        const std::vector<std::uint8_t> head(bits.begin(),
                                             bits.begin() + static_cast<std::ptrdiff_t>(n));
        SCOPED_TRACE(::testing::Message() << "n = " << n);
        EXPECT_TRUE(golden::exact(scrambled(2, 5, 9, head), std::span(full).first(n)));
    }
}

// Nothing outside the span is touched.
TEST(ScrambleProperty, WritesOnlyInsideSpan) {
    std::vector<std::uint8_t> buf(64 + 16, 0);
    lte::ul_scramble(1, 2, 3, std::span(buf).subspan(8, 64));
    EXPECT_EQ(std::count(buf.begin(), buf.begin() + 8, 0), 8);
    EXPECT_EQ(std::count(buf.end() - 8, buf.end(), 0), 8);
}

// ---------------------------------------------------------------------------------------------
// Contracts. Any LTE_EXPECTS message passes, so the condition can be written any way.

TEST(ScrambleDeathTest, SubframeOutOfRangeAborts) {
    std::vector<std::uint8_t> bits(8, 0);
    EXPECT_DEATH(lte::ul_scramble(10, 0, 1, bits), "contract violated");
}

TEST(ScrambleDeathTest, CellIdOutOfRangeAborts) {
    std::vector<std::uint8_t> bits(8, 0);
    EXPECT_DEATH(lte::ul_scramble(0, 504, 1, bits), "contract violated");
}

TEST(ScrambleDeathTest, NonBinaryInputAborts) {
    std::vector<std::uint8_t> bits(8, 0);
    bits[5] = 2;
    EXPECT_DEATH(lte::ul_scramble(0, 0, 1, bits), "contract violated");
}

}  // namespace

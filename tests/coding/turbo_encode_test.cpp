#include "lte/coding/turbo_encode.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "golden/compare.hpp"
#include "golden/golden.hpp"

namespace {

// Three streams, each with four tail bits.
constexpr std::size_t coded_size(std::size_t k) { return 3 * (k + 4); }

// Prefilled with 0xAA: not 0 or 1, so a bit turbo_encode() never writes shows up.
std::vector<std::uint8_t> encode(std::span<const std::uint8_t> in) {
    std::vector<std::uint8_t> out(coded_size(in.size()), 0xAA);
    lte::turbo_encode(in, out);
    return out;
}

// Compares one stream at a time, so a failure says which part is wrong: d1 is encoder 1, and d2 is
// the interleaver and encoder 2. The last four bits of each stream are the tail.
void expect_streams(std::span<const std::uint8_t> got, std::span<const std::uint8_t> want) {
    ASSERT_EQ(got.size(), want.size());
    const std::size_t len = want.size() / 3;
    for (std::size_t j = 0; j < 3; ++j) {
        SCOPED_TRACE(::testing::Message() << "stream d" << j << ", tail starts at " << len - 4);
        EXPECT_TRUE(golden::exact(got.subspan(j * len, len), want.subspan(j * len, len)));
    }
}

// ---------------------------------------------------------------------------------------------
// Golden vectors against lteTurboEncode (gen_turbo.m).

struct Case {
    std::size_t k;
    std::size_t filler;
};

constexpr Case kCases[] = {{40, 0}, {40, 1}, {40, 16}, {528, 15}, {4096, 39}, {6144, 63}};

class TurboEncodeGolden : public ::testing::TestWithParam<Case> {};

TEST_P(TurboEncodeGolden, MatchesLteTurboEncode) {
    const auto [k, filler] = GetParam();
    const std::string base = "coding/turbo_k" + std::to_string(k) + "_f" + std::to_string(filler);
    const auto in = golden::load<std::uint8_t>(base + "_in");
    const auto coded = golden::load<std::int32_t>(base + "_out");
    ASSERT_EQ(in.data.size(), k);
    ASSERT_EQ(coded.data.size(), coded_size(k));

    // Toolbox marks filler in d0 and d1 as -1. We write 0 there, and rate matching skips those
    // positions using the filler count.
    ASSERT_EQ(std::ranges::count(coded.data, -1), static_cast<std::ptrdiff_t>(2 * filler));
    std::vector<std::uint8_t> want(coded.data.size());
    std::ranges::transform(coded.data, want.begin(),
                           [](std::int32_t b) { return static_cast<std::uint8_t>(b == 1); });

    expect_streams(encode(in.data), want);
}

INSTANTIATE_TEST_SUITE_P(TurboEncode, TurboEncodeGolden, ::testing::ValuesIn(kCases),
                         [](const auto &param_info) {
                             return "k" + std::to_string(param_info.param.k) + "_f" +
                                    std::to_string(param_info.param.filler);
                         });

// All 188 block sizes, back to back in one vector. Checks every row of the interleaver table.
TEST(TurboEncodeAllSizes, MatchesLteTurboEncode) {
    const auto in = golden::load<std::uint8_t>("coding/turbo_allk_in");
    const auto want = golden::load<std::uint8_t>("coding/turbo_allk_out");
    const auto sizes = in.config.at("block_sizes").get<std::vector<std::size_t>>();
    ASSERT_EQ(sizes.size(), 188U);

    std::size_t in_pos = 0;
    std::size_t out_pos = 0;
    for (const std::size_t k : sizes) {
        SCOPED_TRACE(::testing::Message() << "K = " << k);
        ASSERT_LE(in_pos + k, in.data.size());
        ASSERT_LE(out_pos + coded_size(k), want.data.size());
        expect_streams(encode(std::span(in.data).subspan(in_pos, k)),
                       std::span(want.data).subspan(out_pos, coded_size(k)));
        // Stop at the first bad size instead of reporting up to 188 of them.
        if (HasFailure()) return;
        in_pos += k;
        out_pos += coded_size(k);
    }
    EXPECT_EQ(in_pos, in.data.size());
    EXPECT_EQ(out_pos, want.data.size());
}

// ---------------------------------------------------------------------------------------------
// Properties. No MATLAB needed.

// The registers start at zero and zeros keep them there, tail included.
TEST(TurboEncodeProperty, ZerosEncodeToZeros) {
    const std::vector<std::uint8_t> in(40, 0);
    EXPECT_TRUE(golden::exact(encode(in), std::vector<std::uint8_t>(coded_size(40), 0)));
}

TEST(TurboEncodeProperty, WritesOnlyInsideSpan) {
    for (const std::size_t k : {40U, 6144U}) {
        SCOPED_TRACE(::testing::Message() << "K = " << k);
        const std::vector<std::uint8_t> in(k, 1);
        std::vector<std::uint8_t> buf(coded_size(k) + 16, 0xAA);
        lte::turbo_encode(in, std::span(buf).subspan(8, coded_size(k)));
        EXPECT_EQ(std::count(buf.begin(), buf.begin() + 8, 0xAA), 8);
        EXPECT_EQ(std::count(buf.end() - 8, buf.end(), 0xAA), 8);
    }
}

// ---------------------------------------------------------------------------------------------
// Contracts.

TEST(TurboEncodeDeathTest, IllegalBlockSizeAborts) {
    for (const std::size_t k : {0U, 39U, 41U, 520U, 6208U}) {
        SCOPED_TRACE(::testing::Message() << "K = " << k);
        const std::vector<std::uint8_t> in(k, 0);
        std::vector<std::uint8_t> out(coded_size(k));
        EXPECT_DEATH(lte::turbo_encode(in, out), "contract violated");
    }
}

TEST(TurboEncodeDeathTest, WrongOutputSizeAborts) {
    const std::vector<std::uint8_t> in(40, 0);
    for (const std::size_t n : {40U, 120U, 131U, 133U}) {
        SCOPED_TRACE(::testing::Message() << "out.size() = " << n);
        std::vector<std::uint8_t> out(n);
        EXPECT_DEATH(lte::turbo_encode(in, out), "contract violated");
    }
}

}  // namespace

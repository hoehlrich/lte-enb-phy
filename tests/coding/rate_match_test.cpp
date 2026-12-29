#include "lte/coding/rate_match.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "golden/compare.hpp"
#include "golden/golden.hpp"

namespace {

constexpr std::size_t coded_size(std::size_t k) { return 3 * (k + 4); }

// Prefilled with 0xAA: not 0 or 1, so a bit rate_match() never writes shows up.
std::vector<std::uint8_t> run(std::span<const std::uint8_t> in, std::size_t filler, std::size_t rv,
                              std::size_t outlen) {
    std::vector<std::uint8_t> out(outlen, 0xAA);
    lte::rate_match(in, filler, rv, out);
    return out;
}

// ---------------------------------------------------------------------------------------------
// Golden vectors against lteRateMatchTurbo (gen_rate_match.m).

struct Case {
    std::size_t k;
    std::size_t filler;
    std::size_t outlen;
    std::size_t rv;
};

std::vector<Case> golden_cases() {
    struct BlockCase {
        std::size_t k;
        std::size_t filler;
        std::size_t outlens[3];
    };
    constexpr BlockCase kBlocks[] = {
        {40, 0, {50, 132, 300}},
        {40, 16, {50, 100, 300}},
        {528, 15, {500, 1728, 3456}},
        {6144, 63, {3456, 18444, 22000}},
    };
    std::vector<Case> cases;
    for (const auto &b : kBlocks) {
        for (const std::size_t outlen : b.outlens) {
            for (std::size_t rv = 0; rv < 4; ++rv) {
                cases.push_back({b.k, b.filler, outlen, rv});
            }
        }
    }
    return cases;
}

class RateMatchGolden : public ::testing::TestWithParam<Case> {};

TEST_P(RateMatchGolden, MatchesLteRateMatchTurbo) {
    const auto [k, filler, outlen, rv] = GetParam();
    const std::string prefix =
        "coding/rate_match_k" + std::to_string(k) + "_f" + std::to_string(filler);
    const auto in = golden::load<std::uint8_t>(prefix + "_in");
    const auto want = golden::load<std::uint8_t>(prefix + "_e" + std::to_string(outlen) + "_rv" +
                                                 std::to_string(rv) + "_out");

    ASSERT_EQ(in.config.at("block_size").get<std::size_t>(), k);
    ASSERT_EQ(in.config.at("filler").get<std::size_t>(), filler);
    ASSERT_EQ(want.config.at("block_size").get<std::size_t>(), k);
    ASSERT_EQ(want.config.at("filler").get<std::size_t>(), filler);
    ASSERT_EQ(want.config.at("outlen").get<std::size_t>(), outlen);
    ASSERT_EQ(want.config.at("rv").get<std::size_t>(), rv);
    ASSERT_EQ(in.data.size(), coded_size(k));
    ASSERT_EQ(want.data.size(), outlen);

    EXPECT_TRUE(golden::exact(run(in.data, filler, rv, outlen), want.data));
}

INSTANTIATE_TEST_SUITE_P(RateMatch, RateMatchGolden, ::testing::ValuesIn(golden_cases()),
                         [](const auto &param_info) {
                             const Case &c = param_info.param;
                             return "k" + std::to_string(c.k) + "_f" + std::to_string(c.filler) +
                                    "_e" + std::to_string(c.outlen) + "_rv" + std::to_string(c.rv);
                         });

// ---------------------------------------------------------------------------------------------
// Properties. No MATLAB needed.

TEST(RateMatchProperty, ZerosMapToZeros) {
    const std::vector<std::uint8_t> in(coded_size(40), 0);
    for (std::size_t rv = 0; rv < 4; ++rv) {
        SCOPED_TRACE(::testing::Message() << "rv = " << rv);
        EXPECT_TRUE(golden::exact(run(in, 0, rv, 200), std::vector<std::uint8_t>(200, 0)));
        EXPECT_TRUE(golden::exact(run(in, 16, rv, 200), std::vector<std::uint8_t>(200, 0)));
    }
}

// Bit selection starts at k0 and walks the circular buffer regardless of out.size().
TEST(RateMatchProperty, ShorterOutputIsPrefix) {
    const auto in = golden::load<std::uint8_t>("coding/rate_match_k40_f16_in");
    for (std::size_t rv = 0; rv < 4; ++rv) {
        const auto full = run(in.data, 16, rv, 300);
        for (const std::size_t n : {1U, 17U, 50U, 100U, 299U}) {
            SCOPED_TRACE(::testing::Message() << "rv = " << rv << ", outlen = " << n);
            EXPECT_TRUE(golden::exact(run(in.data, 16, rv, n), std::span(full).first(n)));
        }
    }
}

// Skipping dummy bits and the 2 * filler NULL positions leaves 3 * (K + 4) - 2 * filler valid
// bits in the circular buffer, so the output repeats with that exact period.
TEST(RateMatchProperty, OutputRepeatsWithCircularBufferPeriod) {
    for (const auto &[name, k, filler] : {
             std::tuple{"coding/rate_match_k40_f0_in", 40U, 0U},
             std::tuple{"coding/rate_match_k40_f16_in", 40U, 16U},
         }) {
        const auto in = golden::load<std::uint8_t>(name);
        const std::size_t period = coded_size(k) - 2 * filler;
        for (std::size_t rv = 0; rv < 4; ++rv) {
            SCOPED_TRACE(::testing::Message()
                         << "K = " << k << ", F = " << filler << ", rv = " << rv);
            const auto out = run(in.data, filler, rv, 2 * period + 17);
            EXPECT_TRUE(golden::exact(std::span(out).subspan(0, period),
                                      std::span(out).subspan(period, period)));
            EXPECT_TRUE(golden::exact(std::span(out).subspan(0, 17),
                                      std::span(out).subspan(2 * period, 17)));
        }
    }
}

TEST(RateMatchProperty, EmptyOutputIsNoOp) {
    const std::vector<std::uint8_t> in(coded_size(40), 1);
    std::vector<std::uint8_t> out;
    lte::rate_match(in, 0, 0, out);
    EXPECT_TRUE(out.empty());
}

TEST(RateMatchProperty, WritesOnlyInsideSpan) {
    for (const auto &[k, outlen] : {std::pair{40U, 132U}, std::pair{6144U, 3456U}}) {
        SCOPED_TRACE(::testing::Message() << "K = " << k);
        const std::vector<std::uint8_t> in(coded_size(k), 1);
        std::vector<std::uint8_t> buf(outlen + 16, 0xAA);
        lte::rate_match(in, 0, 0, std::span(buf).subspan(8, outlen));
        EXPECT_EQ(std::count(buf.begin(), buf.begin() + 8, 0xAA), 8);
        EXPECT_EQ(std::count(buf.end() - 8, buf.end(), 0xAA), 8);
    }
}

// ---------------------------------------------------------------------------------------------
// Contracts.

TEST(RateMatchDeathTest, IllegalInputSizeAborts) {
    std::vector<std::uint8_t> out(64);
    for (const std::size_t n : {0U, 3U, 12U, 129U, 131U, 133U, 135U, 1572U, 18636U}) {
        SCOPED_TRACE(::testing::Message() << "in.size() = " << n);
        const std::vector<std::uint8_t> in(n, 0);
        EXPECT_DEATH(lte::rate_match(in, 0, 0, out), "contract violated");
    }
}

TEST(RateMatchDeathTest, FillerOutOfRangeAborts) {
    const std::vector<std::uint8_t> in(coded_size(40), 0);
    std::vector<std::uint8_t> out(64);
    for (const std::size_t filler : {40U, 41U, 100U}) {
        SCOPED_TRACE(::testing::Message() << "filler = " << filler);
        EXPECT_DEATH(lte::rate_match(in, filler, 0, out), "contract violated");
    }
}

TEST(RateMatchDeathTest, RvOutOfRangeAborts) {
    const std::vector<std::uint8_t> in(coded_size(40), 0);
    std::vector<std::uint8_t> out(64);
    for (const std::size_t rv : {4U, 5U, 100U}) {
        SCOPED_TRACE(::testing::Message() << "rv = " << rv);
        EXPECT_DEATH(lte::rate_match(in, 0, rv, out), "contract violated");
    }
}

// One bad byte anywhere aborts, including at a filler position and in the tail bits. 0xFF matters
// most: it is the internal <NULL> marker, so it would be dropped from the output unnoticed.
TEST(RateMatchDeathTest, NonBitInputAborts) {
    constexpr std::size_t kFiller = 16;
    std::vector<std::uint8_t> out(64);
    for (const std::uint8_t bad : {std::uint8_t{2}, std::uint8_t{0xFF}}) {
        // First filler bit, first data bit of d0, first bit of d2, last tail bit.
        for (const std::size_t pos : {std::size_t{0}, kFiller, std::size_t{88}, std::size_t{131}}) {
            SCOPED_TRACE(::testing::Message() << "in[" << pos << "] = " << int{bad});
            std::vector<std::uint8_t> in(coded_size(40), 0);
            in[pos] = bad;
            EXPECT_DEATH(lte::rate_match(in, kFiller, 0, out), "contract violated");
        }
    }
}

}  // namespace

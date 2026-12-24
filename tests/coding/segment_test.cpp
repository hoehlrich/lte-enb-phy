#include "lte/coding/segment.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "golden/compare.hpp"
#include "golden/golden.hpp"

namespace {

// The input lengths gen_segment.m writes.
constexpr std::size_t kLengths[] = {24,   40,   41,   512,  513,   1024, 1025,
                                    2048, 2049, 6144, 6145, 12240, 12241};

// Prefilled with 0xAA: not 0 or 1, so a bit segment() never writes shows up.
std::vector<std::uint8_t> run(const lte::SegmentPlan &plan, std::span<const std::uint8_t> in) {
    std::vector<std::uint8_t> out(plan.bits_to_fit + plan.filler, 0xAA);
    lte::segment(plan, in, out);
    return out;
}

// ---------------------------------------------------------------------------------------------
// Golden vectors against lteCodeBlockSegment (gen_segment.m).

class SegmentGolden : public ::testing::TestWithParam<std::size_t> {};

TEST_P(SegmentGolden, MatchesLteCodeBlockSegment) {
    const std::size_t len = GetParam();
    const std::string base = "coding/segment_b" + std::to_string(len);
    const auto in = golden::load<std::uint8_t>(base + "_in");
    ASSERT_EQ(in.data.size(), len);

    const lte::SegmentPlan plan(len);
    const auto out = run(plan, in.data);

    std::size_t pos = 0;
    std::size_t filler = 0;
    for (std::size_t r = 0; r < plan.num_blocks; ++r) {
        SCOPED_TRACE(::testing::Message() << "block " << r);
        const auto want = golden::load<std::int32_t>(base + "_r" + std::to_string(r));
        ASSERT_EQ(want.config.at("num_blocks").get<std::size_t>(), plan.num_blocks);

        const std::size_t k = r < plan.num_small ? plan.smaller_size : plan.larger_size;
        ASSERT_EQ(want.data.size(), k);
        ASSERT_LE(pos + k, out.size());

        // Toolbox marks filler as -1. segment() writes it as 0 and records the count in the plan.
        std::vector<std::uint8_t> bits(k);
        for (std::size_t i = 0; i < k; ++i) {
            filler += want.data[i] < 0 ? 1U : 0U;
            bits[i] = want.data[i] == 1 ? 1 : 0;
        }
        EXPECT_TRUE(golden::exact(std::span(out).subspan(pos, k), bits));
        pos += k;
    }
    EXPECT_EQ(pos, out.size());
    EXPECT_EQ(filler, plan.filler);
}

INSTANTIATE_TEST_SUITE_P(Segment, SegmentGolden, ::testing::ValuesIn(kLengths),
                         [](const auto &param_info) {
                             return "b" + std::to_string(param_info.param);
                         });

// ---------------------------------------------------------------------------------------------
// Properties. No MATLAB needed.

TEST(SegmentProperty, WritesOnlyInsideSpan) {
    for (std::size_t len : {24U, 6144U, 12241U}) {
        SCOPED_TRACE(::testing::Message() << "B = " << len);
        const lte::SegmentPlan plan(len);
        const std::vector<std::uint8_t> in(len, 1);
        const std::size_t n = plan.bits_to_fit + plan.filler;
        std::vector<std::uint8_t> buf(n + 16, 0xAA);
        lte::segment(plan, in, std::span(buf).subspan(8, n));
        EXPECT_EQ(std::count(buf.begin(), buf.begin() + 8, 0xAA), 8);
        EXPECT_EQ(std::count(buf.end() - 8, buf.end(), 0xAA), 8);
    }
}

// ---------------------------------------------------------------------------------------------
// Contracts.

TEST(SegmentDeathTest, WrongInputSizeAborts) {
    const lte::SegmentPlan plan(100);
    const std::vector<std::uint8_t> in(99, 0);
    std::vector<std::uint8_t> out(plan.bits_to_fit + plan.filler);
    EXPECT_DEATH(lte::segment(plan, in, out), "contract violated");
}

TEST(SegmentDeathTest, WrongOutputSizeAborts) {
    const lte::SegmentPlan plan(100);
    const std::vector<std::uint8_t> in(100, 0);
    std::vector<std::uint8_t> out(plan.bits_to_fit + plan.filler - 1);
    EXPECT_DEATH(lte::segment(plan, in, out), "contract violated");
}

}  // namespace

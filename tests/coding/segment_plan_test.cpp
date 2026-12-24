#include <gtest/gtest.h>

#include <cstddef>
#include <string>

#include "lte/coding/segment.hpp"

namespace {

struct PlanCase {
    std::size_t len;           // B
    std::size_t crc_len;       // L
    std::size_t num_blocks;    // C
    std::size_t bits_to_fit;   // B'
    std::size_t larger_size;   // K+
    std::size_t smaller_size;  // K-
    std::size_t num_large;     // C+
    std::size_t num_small;     // C-
    std::size_t filler;        // F
};

// The preset lengths in the segmentation artifact, worked by hand from 36.212 5.1.2.
constexpr PlanCase kCases[] = {
    // B, L, C, B', K+, K-, C+, C-, F
    {24, 0, 1, 24, 40, 0, 1, 0, 16},              // below the smallest size
    {41, 0, 1, 41, 48, 0, 1, 0, 7},               // step of 8
    {513, 0, 1, 513, 528, 0, 1, 0, 15},           // step changes to 16
    {6144, 0, 1, 6144, 6144, 0, 1, 0, 0},         // largest single block
    {6145, 24, 2, 6193, 3136, 3072, 1, 1, 15},    // first split
    {12241, 24, 3, 12313, 4160, 4096, 1, 2, 39},  // three blocks, two sizes
};

class SegmentPlanCase : public ::testing::TestWithParam<PlanCase> {};

TEST_P(SegmentPlanCase, MatchesHandWorkedValues) {
    const PlanCase want = GetParam();
    const lte::SegmentPlan got(want.len);

    EXPECT_EQ(got.input_len, want.len);
    EXPECT_EQ(got.crc_len, want.crc_len);
    EXPECT_EQ(got.num_blocks, want.num_blocks);
    EXPECT_EQ(got.bits_to_fit, want.bits_to_fit);
    EXPECT_EQ(got.larger_size, want.larger_size);
    EXPECT_EQ(got.smaller_size, want.smaller_size);
    EXPECT_EQ(got.num_large, want.num_large);
    EXPECT_EQ(got.num_small, want.num_small);
    EXPECT_EQ(got.filler, want.filler);
}

INSTANTIATE_TEST_SUITE_P(SegmentPlan, SegmentPlanCase, ::testing::ValuesIn(kCases),
                         [](const auto &param_info) {
                             return "b" + std::to_string(param_info.param.len);
                         });

// Every length up to the largest LTE transport block plus its CRC.
TEST(SegmentPlanProperty, BlocksHoldExactlyTheBitsAndFiller) {
    for (std::size_t len = 1; len <= 75400; ++len) {
        const lte::SegmentPlan p(len);
        SCOPED_TRACE(::testing::Message() << "B = " << len);
        ASSERT_EQ(p.num_small + p.num_large, p.num_blocks);
        ASSERT_EQ(p.num_small * p.smaller_size + p.num_large * p.larger_size,
                  p.bits_to_fit + p.filler);
        ASSERT_EQ(p.bits_to_fit, len + p.num_blocks * p.crc_len);
        ASSERT_LE(p.larger_size, lte::kMaxCodeBlockSize);
        ASSERT_GE(p.larger_size, 40U);
    }
}

TEST(SegmentPlanDeathTest, EmptyInputAborts) {
    EXPECT_DEATH(lte::SegmentPlan{0}, "contract violated");
}

}  // namespace

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace lte {

inline constexpr std::size_t kMaxCodeBlockSize = 6144;  // Z
inline constexpr std::size_t kCrcLen = 24;              // CRC24B

struct SegmentPlan {
    std::size_t input_len;     // B
    std::size_t crc_len;       // L
    std::size_t num_blocks;    // C
    std::size_t bits_to_fit;   // B'
    std::size_t larger_size;   // K+
    std::size_t smaller_size;  // K-
    std::size_t num_large;     // C+
    std::size_t num_small;     // C-
    std::size_t filler;        // F

    explicit SegmentPlan(std::size_t input_len);
};

// Code block segmentation, 36.212 5.1.2
// Precondition: out.size() == plan.bits_to_fit + plan.filler
// Precondition: in.size() == plan.input_len
void segment(const SegmentPlan &plan, std::span<const std::uint8_t> in,
             std::span<std::uint8_t> out);

}  // namespace lte

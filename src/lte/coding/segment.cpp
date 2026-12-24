#include "lte/coding/segment.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

#include "lte/coding/crc.hpp"
#include "lte/common/contract.hpp"

namespace {

constexpr std::size_t kMinCodeBlockSize = 40;

// Spacing of the legal block sizes (36.212 Table 5.1.3-3) in the range that holds k.
constexpr std::size_t size_step(std::size_t k) {
    if (k <= 512) return 8;
    if (k <= 1024) return 16;
    if (k <= 2048) return 32;
    return 64;
}

// Smallest legal block size that holds at least n bits, for n <= 6144.
constexpr std::size_t round_up_to_size(std::size_t n) {
    const std::size_t step = size_step(n);
    return std::max((n + step - 1) / step * step, kMinCodeBlockSize);
}

}  // namespace

namespace lte {

SegmentPlan::SegmentPlan(std::size_t len) : input_len(len) {
    LTE_EXPECTS(input_len > 0);
    if (input_len <= kMaxCodeBlockSize) {
        crc_len = 0;
        num_blocks = 1;
        bits_to_fit = input_len;
    } else {
        crc_len = kCrcLen;
        num_blocks = (input_len + kMaxCodeBlockSize - crc_len - 1) / (kMaxCodeBlockSize - crc_len);
        bits_to_fit = input_len + num_blocks * crc_len;
    }

    larger_size = round_up_to_size((bits_to_fit + num_blocks - 1) / num_blocks);
    // K- is the legal size one below K+. A single block has no smaller size.
    smaller_size = num_blocks > 1 ? larger_size - size_step(larger_size) : 0;
    num_small = (num_blocks * larger_size - bits_to_fit) / (larger_size - smaller_size);
    num_large = num_blocks - num_small;

    filler = num_large * larger_size + num_small * smaller_size - bits_to_fit;
}

void segment(const SegmentPlan &plan, std::span<const std::uint8_t> in,
             std::span<std::uint8_t> out) {
    LTE_EXPECTS(out.size() == plan.bits_to_fit + plan.filler);
    LTE_EXPECTS(in.size() == plan.input_len);

    // Insertion of filler bits
    std::fill_n(out.begin(), plan.filler, std::uint8_t(0));

    std::size_t k = plan.filler;
    std::size_t s = 0;
    std::size_t block_start = 0;

    for (std::size_t r = 0; r < plan.num_blocks; ++r) {
        const std::size_t block_size = r < plan.num_small ? plan.smaller_size : plan.larger_size;
        const std::size_t data_size = block_size - plan.crc_len;
        while (k < block_start + data_size) {
            out[k++] = in[s++];
        }
        if (plan.num_blocks > 1) {
            crc24b(out.subspan(block_start, data_size), out.subspan(k, plan.crc_len));
            k += plan.crc_len;
        }
        block_start = k;
    }
}

}  // namespace lte

#include "lte/coding/rate_match.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "lte/coding/segment.hpp"
#include "lte/common/contract.hpp"

namespace {

constexpr std::uint8_t kNull = 0xFF;     // <NULL>
constexpr std::size_t kNumColumns = 32;  // C_subblock_TC
constexpr auto kIppTable =
    std::to_array<std::size_t>({0, 16, 8, 24, 4, 20, 12, 28, 2, 18, 10, 26, 6, 22, 14, 30,
                                1, 17, 9, 25, 5, 21, 13, 29, 3, 19, 11, 27, 7, 23, 15, 31});

static_assert(kIppTable.size() == 32);

constexpr std::size_t num_interleaver_rows(std::size_t num_bits) {
    return (num_bits + kNumColumns - 1) / kNumColumns;
}

constexpr std::size_t kNumTailBits = 4;
constexpr std::size_t kMaxD = lte::kMaxCodeBlockSize + kNumTailBits;
constexpr std::size_t kMaxSubblockSize = num_interleaver_rows(kMaxD) * kNumColumns;

using IndexFn = std::size_t (*)(std::size_t k, std::size_t num_rows);

constexpr std::size_t standard_interleave_index(std::size_t k, std::size_t num_rows) {
    return kIppTable[k / num_rows] + kNumColumns * (k % num_rows);
}

constexpr std::size_t shifted_interleave_index(std::size_t k, std::size_t num_rows) {
    return (standard_interleave_index(k, num_rows) + 1) % (num_rows * kNumColumns);
}

// Precondition: stride >= 1 && !y.empty()
// Precondition: out.size() >= (y.size() - 1) * stride + 1
// Precondition: y.size() % kNumColumns == 0
void subblock_interleave(std::span<const std::uint8_t> y, std::span<std::uint8_t> out,
                         std::size_t stride, IndexFn index_fn) {
    LTE_EXPECTS(stride >= 1);
    LTE_EXPECTS(!y.empty());
    LTE_EXPECTS(out.size() >= (y.size() - 1) * stride + 1);
    LTE_EXPECTS(y.size() % kNumColumns == 0);

    std::size_t num_rows = y.size() / kNumColumns;
    for (std::size_t i = 0; i < y.size(); i++) {
        out[i * stride] = y[index_fn(i, num_rows)];
    }
}

}  // namespace

namespace lte {

void rate_match(std::span<const std::uint8_t> in, std::size_t filler, std::size_t rv,
                std::span<std::uint8_t> out) {
    LTE_EXPECTS(in.size() % 3 == 0);
    LTE_EXPECTS(in.size() >= 3 * (kMinCodeBlockSize + kNumTailBits));
    const std::size_t num_bits = in.size() / 3;
    const std::size_t block_size = num_bits - kNumTailBits;
    LTE_EXPECTS(is_valid_code_block_size(block_size));
    LTE_EXPECTS(filler < block_size);
    LTE_EXPECTS(rv <= 3);
    for (std::size_t i = 0; i < in.size(); ++i) LTE_EXPECTS(in[i] <= 1);

    std::array<std::uint8_t, kMaxSubblockSize> y0, y1, y2;

    const std::size_t num_rows = num_interleaver_rows(num_bits);

    // Populate y0, y1, y2 from d0, d1, d2
    // Lead y0, y1  with filler + num_dummy <NULL>s
    // Lead y2 with num_dummy <NULL>s
    const std::size_t k_pi = num_rows * kNumColumns;
    std::size_t const num_dummy = k_pi - num_bits;

    std::fill_n(y0.begin(), filler + num_dummy, kNull);
    std::fill_n(y1.begin(), filler + num_dummy, kNull);
    std::fill_n(y2.begin(), num_dummy, kNull);

    const auto sy0 = std::span{y0};
    const auto sy1 = std::span{y1};
    const auto sy2 = std::span{y2};

    std::ranges::copy(in.subspan(filler, num_bits - filler),
                      sy0.subspan(filler + num_dummy).begin());
    std::ranges::copy(in.subspan(num_bits + filler, num_bits - filler),
                      sy1.subspan(filler + num_dummy).begin());
    std::ranges::copy(in.subspan(2 * num_bits, num_bits), sy2.subspan(num_dummy).begin());

    // Interleave each stream into the circular buffer
    std::array<std::uint8_t, 3 * kMaxSubblockSize> w;
    const auto sw = std::span{w};
    subblock_interleave(sy0.first(k_pi), sw.subspan(0, k_pi), 1, standard_interleave_index);
    subblock_interleave(sy1.first(k_pi), sw.subspan(k_pi, 2 * k_pi), 2, standard_interleave_index);
    subblock_interleave(sy2.first(k_pi), sw.subspan(k_pi + 1, 2 * k_pi - 1), 2,
                        shifted_interleave_index);

    // Bit selection
    const std::size_t num_cb = 3 * k_pi;
    std::size_t const k_0 =
        num_rows * (2 * ((num_cb + 8 * num_rows - 1) / (8 * num_rows)) * rv + 2);
    std::size_t k = 0;
    for (std::size_t j = 0; k < out.size(); ++j) {
        const std::size_t i = (k_0 + j) % num_cb;
        if (w[i] != kNull) out[k++] = w[i];
    }
}

}  // namespace lte

#include "lte/mod/qam16.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>

#include "lte/common/contract.hpp"
#include "lte/common/types.hpp"

namespace {

constexpr std::size_t kBitsPerSymbol = 4;
const float kScale = 1 / std::sqrt(10.0f);

}  // namespace

void lte::qam16_map(std::span<const std::uint8_t> bits, std::span<lte::cf32> out) {
    LTE_EXPECTS(bits.size() == kBitsPerSymbol * out.size());

    for (std::size_t i = 0; i < out.size(); ++i) {
        const auto b = bits.subspan(i * kBitsPerSymbol, kBitsPerSymbol);
        for (std::size_t j = 0; j < kBitsPerSymbol; ++j) LTE_EXPECTS(b[j] <= 1);

        out[i] = {(b[0] ? -kScale : kScale) * (b[2] ? 3 : 1),
                  (b[1] ? -kScale : kScale) * (b[3] ? 3 : 1)};
    }
}

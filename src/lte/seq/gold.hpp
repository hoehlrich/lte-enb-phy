#pragma once

#include <cstdint>
#include <span>

namespace lte {

void gen_gold(std::uint32_t cinit, std::span<std::uint8_t> seq);

}

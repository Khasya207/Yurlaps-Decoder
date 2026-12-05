#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace yurlaps::decoder {

struct RchourglassFrame {
    std::uint32_t id{};
};

// RCHourglass sends twelve bytes. The decoder representation used by the
// original protocol exposes three binary phase symbols in each byte's low
// two-bit groups; the ten groups after the fixed 0xF9, 0x16 prefix carry a
// zero-padded 24-bit transponder ID.
std::optional<RchourglassFrame> decode_rchourglass(
    const std::array<std::uint8_t, 12>& bytes);

}  // namespace yurlaps::decoder

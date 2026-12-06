#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace yurlaps::decoder {

struct RchourglassIqFrame {
    std::uint32_t id{};
    std::uint8_t status{};
};

// Decode the 80 raw DPSK bit symbols following an RCH/AMB preamble.
// The firmware sends ten bytes MSB-first after F9 16. softbits are phase
// symbols, represented as 0..255 confidence values.
std::optional<RchourglassIqFrame> decode_rchourglass_iq(
    const std::array<std::uint8_t, 80>& softbits);

}  // namespace yurlaps::decoder

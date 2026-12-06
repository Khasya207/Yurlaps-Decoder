#include "yurlaps_decoder/rchourglass_iq.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace yurlaps::decoder {

std::optional<RchourglassIqFrame> decode_rchourglass_iq(
    const std::array<std::uint8_t, 80>& softbits) {
    // The IQ scanner already compares equal sample positions in adjacent
    // symbols, which recovers the firmware's phase-toggle bit directly.
    // Keep the field extraction deliberately narrow until an authorized
    // capture confirms the ten-byte status-frame layout.
    std::uint32_t value = 0;
    for (std::size_t bit = 0; bit < 32; ++bit) {
        value = (value << 1u) | (softbits[bit] >= 128u ? 1u : 0u);
    }
    const auto id = value >> 8u;
    const auto status = static_cast<std::uint8_t>(value & 0xffu);
    if (id == 0u || id > 0x00ffffffu) return std::nullopt;
    return RchourglassIqFrame{id, status};
}

}  // namespace yurlaps::decoder

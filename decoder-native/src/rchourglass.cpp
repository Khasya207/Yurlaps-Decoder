#include "yurlaps_decoder/rchourglass.hpp"

namespace yurlaps::decoder {

std::optional<RchourglassFrame> decode_rchourglass(
    const std::array<std::uint8_t, 12>& bytes) {
    if (bytes[0] != 0xf9 || bytes[1] != 0x16) return std::nullopt;

    std::uint32_t value = 0;
    // SENDONEBYTE shifts each source byte left and emits its two-bit phase
    // state. The captured byte table is therefore read from the last byte
    // toward byte 2, low two-bit groups first.
    for (int index = 11; index >= 2; --index) {
        auto byte = bytes[static_cast<std::size_t>(index)];
        for (int group = 0; group < 3; ++group) {
            value = (value << 1) | (((byte & 0x03u) == 1u || (byte & 0x03u) == 2u) ? 1u : 0u);
            byte >>= 2;
        }
    }
    if (value > 0x00ffffffu || value == 0) return std::nullopt;
    return RchourglassFrame{value};
}

}  // namespace yurlaps::decoder

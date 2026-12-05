#include "yurlaps_decoder/rchourglass_iq.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

namespace yurlaps::decoder {
namespace {

constexpr std::uint32_t POLY_0 = 0x00eec20fu;
constexpr std::uint32_t POLY_1 = 0x00eec20du;
constexpr int MESSAGE_BITS = 32;
constexpr int STEPS = 40;
constexpr int MAX_PATHS = 96;
// The IQ path has no byte-level CRC to rescue a random preamble. Keep the
// Viterbi acceptance margin tight enough that noise cannot become a frame.
constexpr int MAX_ERRORS = 6;

int parity(std::uint32_t value) {
    int result = 0;
    while (value != 0u) {
        result ^= static_cast<int>(value & 1u);
        value >>= 1u;
    }
    return result;
}

struct Path {
    std::uint64_t history{};
    int previous_symbol{};
    int errors{};
    int score{};
};

bool better(const Path& left, const Path& right) {
    return left.score > right.score;
}

std::uint32_t unpack_message(std::uint64_t history, std::uint8_t& status) {
    const auto message = static_cast<std::uint32_t>(history >> 8u);
    std::uint32_t id = 0;
    status = 0;
    for (int bit = 0; bit < MESSAGE_BITS; ++bit) {
        const auto value = static_cast<unsigned>((message >> bit) & 1u);
        if ((bit & 3) == 0) {
            status = static_cast<std::uint8_t>((status << 1u) | value);
        } else {
            id = (id << 1u) | value;
        }
    }
    return id;
}

}  // namespace

std::optional<RchourglassIqFrame> decode_rchourglass_iq(
    const std::array<std::uint8_t, 80>& softbits) {
    std::array<Path, MAX_PATHS> paths{};
    std::array<Path, MAX_PATHS * 2> candidates{};
    std::size_t path_count = 1;

    for (int step = 0; step < STEPS; ++step) {
        std::size_t candidate_count = 0;
        const int received_a = static_cast<int>(softbits[static_cast<std::size_t>(step * 2)]) - 128;
        const int received_b = static_cast<int>(softbits[static_cast<std::size_t>(step * 2 + 1)]) - 128;
        for (std::size_t index = 0; index < path_count; ++index) {
            const auto& path = paths[index];
            const int branch_count = step < MESSAGE_BITS ? 2 : 1;
            for (int input = 0; input < branch_count; ++input) {
                const auto history = (path.history << 1u) | static_cast<std::uint64_t>(input);
                const auto register_value = static_cast<std::uint32_t>(history & 0x00ffffffu);
                const int first = path.previous_symbol ^ parity(register_value & POLY_0);
                const int second = first ^ parity(register_value & POLY_1);
                const int mismatch = path.errors
                    + ((first != (received_a >= 0)) ? 1 : 0)
                    + ((second != (received_b >= 0)) ? 1 : 0);
                if (mismatch > MAX_ERRORS || candidate_count == candidates.size()) continue;
                const int score = path.score
                    + (first ? received_a : -received_a)
                    + (second ? received_b : -received_b);
                candidates[candidate_count++] = {history, second, mismatch, score};
            }
        }
        if (candidate_count == 0) return std::nullopt;
        const auto keep = std::min<std::size_t>(MAX_PATHS, candidate_count);
        std::partial_sort(candidates.begin(), candidates.begin() + static_cast<std::ptrdiff_t>(keep),
                          candidates.begin() + static_cast<std::ptrdiff_t>(candidate_count), better);
        std::copy_n(candidates.begin(), keep, paths.begin());
        path_count = keep;
    }

    const auto& best = paths[0];
    std::uint8_t status = 0;
    const auto id = unpack_message(best.history, status);
    if (id == 0u || id > 0x00ffffffu) return std::nullopt;
    return RchourglassIqFrame{id, status};
}

}  // namespace yurlaps::decoder

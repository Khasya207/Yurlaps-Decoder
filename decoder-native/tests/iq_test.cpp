#include "yurlaps_decoder/iq.hpp"
#include "yurlaps_decoder/yurlaps.hpp"
#include "yurlaps_decoder/rchourglass_iq.hpp"

#include <cassert>
#include <complex>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace yurlaps::decoder;

namespace {

std::array<std::uint8_t, 80> encode_rch_payload(std::uint32_t id, std::uint8_t status) {
    const std::uint32_t value = (id << 8u) | status;
    std::array<std::uint8_t, 80> symbols{};
    for (int bit = 0; bit < 32; ++bit) {
        const auto one = (value & (1u << (31 - bit))) != 0u;
        symbols[static_cast<std::size_t>(bit)] = one ? 255u : 0u;
    }
    return symbols;
}

std::vector<IqSample> make_rch_iq(const std::array<std::uint8_t, 80>& payload,
                                  float carrier_phase) {
    std::vector<IqSample> samples;
    samples.reserve(1 + (16 + 80) * 2 + 1);
    std::complex<float> carrier = std::polar(0.8f, carrier_phase);
    samples.push_back({carrier.real(), carrier.imag()});

    const auto append_channel_symbol = [&samples, &carrier](bool one) {
        if (one) carrier = -carrier;
        samples.push_back({carrier.real(), carrier.imag()});
        samples.push_back({carrier.real(), carrier.imag()});
    };
    for (int bit = 15; bit >= 0; --bit) {
        append_channel_symbol((0xf916u & (1u << bit)) != 0u);
    }
    for (const auto symbol : payload) {
        append_channel_symbol(symbol > 127u);
    }
    samples.push_back({carrier.real(), carrier.imag()});
    return samples;
}

}  // namespace

int main() {
    std::vector<IqSample> samples;
    const auto payload = encode_yurlaps(2504260u);
    const auto append_symbol = [&samples](float sign) {
        const auto value = std::polar(0.8f, 0.71f) * sign;
        samples.push_back({value.real(), value.imag()});
        samples.push_back({value.real(), value.imag()});
    };
    for (int repeat = 0; repeat < 3; ++repeat) {
        for (int symbol = 0; symbol < 4; ++symbol) append_symbol(-1.0f);
        for (int symbol = 0; symbol < 16; ++symbol) {
            append_symbol((YURLAPS_PREAMBLE & (1u << (15 - symbol))) ? 1.0f : -1.0f);
        }
        for (const auto bit : payload) append_symbol(bit > 127u ? 1.0f : -1.0f);
        for (int symbol = 0; symbol < 4; ++symbol) {
            append_symbol((YURLAPS_TAIL_PATTERN & (1u << (3 - symbol))) ? 1.0f : -1.0f);
        }
        samples.insert(samples.end(), 100, {0.0f, 0.0f});
    }

    IqDecoder decoder;
    std::vector<IqPassing> passings;
    decoder.set_callback([&passings](const IqPassing& passing) { passings.push_back(passing); });
    decoder.feed(samples);
    decoder.flush();
    assert(passings.size() == 1);
    assert(passings.front().protocol == IqProtocol::YURLAPS);
    assert(passings.front().id == 2504260u);
    assert(passings.front().hits == 3u);
    assert(passings.front().mer_db > 20.0f);

    IqDecoder timed_decoder;
    std::vector<IqPassing> timed;
    timed_decoder.set_callback([&timed](const IqPassing& passing) { timed.push_back(passing); });
    std::vector<IqSample> prefix(500, {0.0f, 0.0f});
    timed_decoder.feed(prefix, 100'000);
    timed_decoder.feed(samples, 300'000);
    timed_decoder.flush();
    assert(timed.size() == 1);
    assert(timed.front().timestamp_us >= 300'000);

    const auto rch_payload = encode_rch_payload(0x23e355u, 0xffu);
    const auto rch_frame = decode_rchourglass_iq(rch_payload);
    assert(rch_frame && rch_frame->id == 0x23e355u && rch_frame->status == 0xffu);

    const auto rch_frame_samples = make_rch_iq(rch_payload, 1.17f);
    std::vector<IqSample> rch_samples;
    rch_samples.insert(rch_samples.end(), rch_frame_samples.begin(), rch_frame_samples.end());
    rch_samples.insert(rch_samples.end(), 100, {0.0f, 0.0f});
    rch_samples.insert(rch_samples.end(), rch_frame_samples.begin(), rch_frame_samples.end());

    IqDecoder rch_decoder;
    std::vector<IqHit> rch_hits;
    std::vector<IqPassing> rch_passings;
    rch_decoder.set_hit_callback([&rch_hits](const IqHit& hit) { rch_hits.push_back(hit); });
    rch_decoder.set_callback([&rch_passings](const IqPassing& passing) {
        rch_passings.push_back(passing);
    });
    const std::size_t split = rch_samples.size() / 2;
    rch_decoder.feed(std::vector<IqSample>(rch_samples.begin(), rch_samples.begin() + split));
    rch_decoder.feed(std::vector<IqSample>(rch_samples.begin() + split, rch_samples.end()));
    rch_decoder.flush();
    assert(rch_hits.size() == 2);
    assert(rch_hits.front().protocol == IqProtocol::RCHOURGLASS);
    assert(rch_hits.front().id == 0x23e355u);
    assert(rch_hits.front().status == 0xffu);
    assert(rch_passings.size() == 1);
    assert(rch_passings.front().protocol == IqProtocol::RCHOURGLASS);
    assert(rch_passings.front().id == 0x23e355u);
    assert(rch_passings.front().hits == 2u);

    std::cout << "iq tests passed\n";
}

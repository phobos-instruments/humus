// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/analysis/BeatDetector.h"

#include <cstddef>
#include <cstdint>

namespace hum {

std::vector<float> monoOf(const juce::AudioBuffer<float>& buf) {
    const int chans = buf.getNumChannels();
    std::vector<float> mono((std::size_t) buf.getNumSamples(), 0.0f);
    if (chans <= 0) return mono;
    for (int c = 0; c < chans; ++c) {
        const float* src = buf.getReadPointer(c);
        for (std::size_t i = 0; i < mono.size(); ++i) mono[i] += src[i];
    }
    for (auto& v : mono) v /= (float) chans;
    return mono;
}

BeatEstimate detectBeat(const juce::AudioBuffer<float>& buf, double sampleRate, double minBpm, double maxBpm) {
    if (buf.getNumChannels() == 0) return {};
    const auto mono = monoOf(buf);
    return estimateBeat(mono.data(), (std::int64_t) mono.size(), sampleRate, minBpm, maxBpm);
}

}

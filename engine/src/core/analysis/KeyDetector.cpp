// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/analysis/KeyDetector.h"

#include <cstdint>

namespace hum {

KeyEstimate detectKey(const juce::AudioBuffer<float>& buf, double sampleRate) {
    if (buf.getNumChannels() == 0) return {};
    const auto mono = monoOf(buf);
    return estimateKey(mono.data(), (std::int64_t) mono.size(), sampleRate);
}

}

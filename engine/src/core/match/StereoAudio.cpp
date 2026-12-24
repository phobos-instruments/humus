// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/match/StereoAudio.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace hum::match {

void StereoAudio::append(const float* const* channels, int channelCount, int frameCount) {
    if (channels == nullptr || channelCount <= 0 || frameCount <= 0) return;
    const float* l = channels[0];
    const float* r = channelCount > 1 ? channels[1] : channels[0];
    left.insert(left.end(), l, l + frameCount);
    right.insert(right.end(), r, r + frameCount);
}

MixFingerprint fingerprintOfSpan(const StereoAudio& audio, double fromSeconds, double toSeconds) {
    const std::size_t frames = audio.frames();
    auto at = [&](double seconds) {
        return std::min(frames, (std::size_t) std::max(0.0, std::round(seconds * audio.sampleRate)));
    };
    std::size_t from = at(fromSeconds), to = toSeconds > fromSeconds ? at(toSeconds) : frames;
    if (to <= from) {
        from = 0;
        to = frames;
    }
    return fingerprintOf(audio.left.data() + from, audio.right.data() + from, to - from, audio.sampleRate);
}

}

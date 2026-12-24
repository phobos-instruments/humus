// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include <juce_core/juce_core.h>

#include "gui/video/VisualPlan.h"

namespace hum {

struct PackageHits {
    float prevBand[4] = {};
    float hits[4] = {};
};

inline std::vector<std::pair<std::string, float>> packageInputs(const visual::Step& s, PackageHits& h, float dt) {
    std::vector<std::pair<std::string, float>> out;
    const auto put = [&out](const char* name, float v) { out.emplace_back(name, v); };
    const auto* b = s.bands.band;
    put("syn_Time", s.time);
    put("syn_BPM", s.bpm);
    put("syn_BeatTime", s.beat);
    put("syn_OnBeat", s.onBeat);
    put("syn_Level", s.bands.level);
    put("syn_BassLevel", 0.5f * (b[0] + b[1]));
    put("syn_MidLevel", 0.5f * (b[2] + b[3]));
    put("syn_MidHighLevel", 0.5f * (b[4] + b[5]));
    put("syn_HighLevel", 0.5f * (b[6] + b[7]));
    put("syn_Intensity", s.bands.level);
    put("syn_Presence", b[5]);
    const float lv[4] = {0.5f * (b[0] + b[1]), 0.5f * (b[2] + b[3]),
                         0.5f * (b[4] + b[5]), 0.5f * (b[6] + b[7])};
    for (int k = 0; k < 4; ++k) {
        h.hits[k] = juce::jmax(h.hits[k] * std::exp(-dt * 8.0f),
                                juce::jlimit(0.0f, 1.0f,
                                             (lv[k] - h.prevBand[k]) * 12.0f));
        h.prevBand[k] = lv[k];
    }
    put("syn_BassHits", h.hits[0]);
    put("syn_MidHits", h.hits[1]);
    put("syn_MidHighHits", h.hits[2]);
    put("syn_HighHits", h.hits[3]);
    put("syn_Hits", juce::jmax(juce::jmax(h.hits[0], h.hits[1]),
                                 juce::jmax(h.hits[2], h.hits[3])));
    put("syn_BassPresence", lv[0]);
    put("syn_MidPresence", lv[1]);
    put("syn_MidHighPresence", lv[2]);
    put("syn_HighPresence", lv[3]);
    const float beatIdx = std::floor(s.beat);
    put("syn_RandomOnBeat",
          std::abs(std::sin(beatIdx * 12.9898f) * 43758.5453f)
              - std::floor(std::abs(std::sin(beatIdx * 12.9898f) * 43758.5453f)));
    put("syn_ToggleOnBeat", std::fmod(beatIdx, 2.0f));
    put("syn_FadeInOut", 1.0f);
    put("syn_InputLevel", s.bands.level);
    put("syn_PrimeAndBang", s.onBeat);
    put("syn_PrimeBang", s.onBeat);
    put("syn_BPMConfidence", 1.0f);
    for (const char* clock : {"syn_BassTime", "syn_MidTime", "syn_MidHighTime", "syn_HighTime", "syn_CurvedTime"})
        put(clock, s.time);
    const float tau = juce::MathConstants<float>::twoPi;
    put("syn_BPMSin", 0.5f + 0.5f * std::sin(s.beat * tau));
    put("syn_BPMSin2", 0.5f + 0.5f * std::sin(s.beat * tau * 0.5f));
    put("syn_BPMSin4", 0.5f + 0.5f * std::sin(s.beat * tau * 0.25f));
    put("syn_BPMTri", std::abs(std::fmod(s.beat, 2.0f) - 1.0f));
    put("syn_BPMTri2", std::abs(std::fmod(s.beat * 0.5f, 2.0f) - 1.0f));
    put("syn_BPMTri4", std::abs(std::fmod(s.beat * 0.25f, 2.0f) - 1.0f));
    put("syn_BPMTwitcher", s.onBeat);
    return out;
}

}

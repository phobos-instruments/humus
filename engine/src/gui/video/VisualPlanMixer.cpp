// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "gui/video/VisualPlanBuilder.h"
#include "hum/dsp/FadeLaw.h"

namespace hum {

namespace {

enum Side { kSideA = 0, kSideThru = 1, kSideB = 2 };

struct Channel {
    int number = 0, src = -1, side = kSideThru;
    float level = 0.0f;
    bool cue = false, mute = false, solo = false, heard = false;
};

int sideWhenUnsaved(int channel, int channels) {
    if (channels != 2) return kSideThru;
    return channel == 1 ? kSideA : kSideB;
}

std::string named(const char* stem, int channel) { return stem + std::to_string(channel); }

float levelsOn(const std::vector<Channel>& chans, int side) {
    float sum = 0.0f;
    for (const auto& c : chans)
        if (c.heard && c.side == side) sum += c.level;
    return sum;
}

struct Shares {
    float gainA = 0.0f, gainB = 0.0f, onA = 0.0f, onB = 0.0f, whole = 1.0f;

    float of(const Channel& c) const {
        if (c.side == kSideA) return gainA * c.level / std::max(1.0f, onA) / whole;
        if (c.side == kSideB) return gainB * c.level / std::max(1.0f, onB) / whole;
        return c.level / whole;
    }
};

int addOn(const std::string& name, int below, int src, float share, visual::Plan& p) {
    visual::Step add;
    add.kind = visual::Step::Mix;
    add.node = name;
    add.mixA = below;
    add.mixB = src;
    add.mixFade = share;
    add.mixLaw = visual::Step::MixLaw::Add;
    p.steps.push_back(std::move(add));
    return (int) p.steps.size() - 1;
}

}

bool VisualPlanBuilder::mixesChannels(const std::string& node) const {
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr) return false;
    for (const auto& p : cm->properties)
        if (p.name == "Level_1" || p.name == "Fade") return true;
    return false;
}

int VisualPlanBuilder::layerOver(const std::string& name, int below, int src, float level, visual::Plan& p) {
    if (src < 0 || level <= 0.0f) return below;
    if (below < 0 && level >= 1.0f) return src;
    visual::Step layer;
    layer.kind = visual::Step::Mix;
    layer.node = name;
    layer.mixA = below;
    layer.mixB = src;
    layer.mixFade = level;
    p.steps.push_back(std::move(layer));
    return (int) p.steps.size() - 1;
}

int VisualPlanBuilder::mixChannels(const std::string& node, int channels, const std::map<std::string, int>& stepOf,
                                   visual::Plan& p, visual::Step& own) {
    std::vector<Channel> chans;
    bool anySolo = false;
    for (int ch = 1; ch <= channels; ++ch) {
        Channel c;
        c.number = ch;
        c.src = sourceStep(node, ch - 1, stepOf, &p);
        c.level = juce::jlimit(0.0f, 1.0f, paramOr(node, named("Level_", ch).c_str(), 1.0f));
        c.side = juce::jlimit(0, 2, (int) std::lround(paramOr(node, named("Side_", ch).c_str(),
                                                              (float) sideWhenUnsaved(ch, channels))));
        c.cue = paramOr(node, named("Cue_", ch).c_str(), 0.0f) >= 0.5f;
        c.mute = paramOr(node, named("Mute_", ch).c_str(), 0.0f) >= 0.5f;
        c.solo = paramOr(node, named("Solo_", ch).c_str(), 0.0f) >= 0.5f;
        anySolo = anySolo || c.solo;
        chans.push_back(c);
    }
    for (auto& c : chans) c.heard = c.src >= 0 && c.level > 0.0f && !c.mute && (c.solo || !anySolo);

    const float fade = crossfadeCut(paramOr(node, "Fade", 0.5f), paramOr(node, "CutA", 0.0f) >= 0.5f,
                                    paramOr(node, "CutB", 0.0f) >= 0.5f);
    const float curve = paramOr(node, "Curve", 0.0f);
    Shares shares;
    shares.gainA = fadeGain(1.0f - fade, curve);
    shares.gainB = fadeGain(fade, curve);
    shares.onA = levelsOn(chans, kSideA);
    shares.onB = levelsOn(chans, kSideB);
    const float crossfade = std::min(1.0f, shares.gainA * std::min(1.0f, shares.onA)
                                               + shares.gainB * std::min(1.0f, shares.onB));
    shares.whole = std::max(1.0f, crossfade + levelsOn(chans, kSideThru));

    std::vector<const Channel*> shown;
    for (const auto& c : chans)
        if (c.heard && shares.of(c) > 0.0f) shown.push_back(&c);
    own.kind = visual::Step::Mix;
    own.mixLaw = visual::Step::MixLaw::Add;
    own.mixA = -1;
    own.mixB = -1;
    own.mixFade = 0.0f;
    int sum = -1;
    for (std::size_t i = 0; i < shown.size(); ++i) {
        const auto& c = *shown[i];
        if (i + 1 < shown.size()) {
            sum = addOn(node + "#" + std::to_string(c.number), sum, c.src, shares.of(c), p);
            continue;
        }
        own.mixA = sum;
        own.mixB = c.src;
        own.mixFade = shares.of(c);
    }

    int cue = -1;
    for (const auto& c : chans)
        if (c.cue) cue = layerOver(node + "#cue" + std::to_string(c.number), cue, c.src, 1.0f, p);
    return cue;
}

}

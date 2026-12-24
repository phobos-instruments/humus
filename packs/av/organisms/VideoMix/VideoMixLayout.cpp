// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include <algorithm>
#include <string>
#include <vector>

#include "VideoMix/VideoMix.h"
#include "hum/LayoutSpec.h"
#include "hum/ParseInt.h"
#include "hum/Registry.h"

namespace hum {
namespace {

constexpr int kPad = 12, kHeaderH = 20, kHalfRackMost = 4;
constexpr int kSideTop = 34, kSideH = 22, kFaderTop = 62, kFaderH = 112, kFaderW = 40;
constexpr int kMuteTop = 180, kMuteW = 24, kMuteH = 16;
constexpr int kCueTop = 202, kCueH = 22, kCueW = 52;
constexpr int kFadeLabelTop = 228, kFadeLabelW = 41, kFadeLabelH = 14;
constexpr int kFadeTop = 244, kFadeH = 44, kCutW = 30, kCutH = 24, kCurveW = 58, kCurveH = 68;
constexpr int kWideSides = 96;

int channelsOf(const std::string& cls) {
    const std::string stem = "VideoMix";
    if (cls == stem) return 2;
    if (cls.rfind(stem, 0) != 0 || cls.size() == stem.size()) return 0;
    const int n = parseBoundedInt(cls.substr(stem.size()));
    return n >= 2 && n <= kVideoMixMostChannels ? n : 0;
}

void addChannel(LayoutSpec& spec, int k, int left, int pitch) {
    using CT = LayoutSpec::ControlType;
    const auto ch = std::to_string(k);
    const int sideW = pitch - 8;
    std::vector<std::string> sides = sideW >= kWideSides ? std::vector<std::string>{"A", "Thru", "B"}
                                                         : std::vector<std::string>{"A", "T", "B"};
    spec.controls.push_back({CT::EnumButtons, "Side_" + ch, "", "", left + 4, kSideTop, sideW, kSideH, 2, false,
                             std::move(sides),
                             {{"tooltip", "Which side of the crossfader this channel plays on: A, B, or Thru past it"}}});
    spec.controls.push_back({CT::VSlider, "Level_" + ch, "", ch, left + (pitch - kFaderW) / 2, kFaderTop, kFaderW,
                             kFaderH, 2, false});
    const int muteLeft = left + (pitch - kCueW) / 2;
    spec.controls.push_back({CT::MiniToggle, "Mute_" + ch, "", "M", muteLeft, kMuteTop, kMuteW, kMuteH, 2, false, {},
                             {{"group", "mute"}, {"tooltip", "Takes this channel off the Mix outlet; Cue still shows it"}}});
    spec.controls.push_back({CT::MiniToggle, "Solo_" + ch, "", "S", muteLeft + kCueW - kMuteW, kMuteTop, kMuteW,
                             kMuteH, 2, false, {},
                             {{"group", "solo"}, {"tooltip", "Plays only the soloed channels on the Mix outlet"}}});
    spec.controls.push_back({CT::LitButton, "Cue_" + ch, "", "Cue", left + (pitch - kCueW) / 2, kCueTop, kCueW,
                             kCueH, 2, false, {},
                             {{"icon", "none"}, {"tooltip", "Watch this channel on the Cue outlet before it goes out"}}});
}

void addCrossfader(LayoutSpec& spec) {
    using CT = LayoutSpec::ControlType;
    const int right = spec.width - kPad - (spec.width > kRackHalfW ? kCurveW + kPad : 0);
    const int cutY = kFadeTop + (kFadeH - kCutH) / 2;
    spec.controls.push_back({CT::Label, "", "", "Fade", (right + kPad - kFadeLabelW) / 2, kFadeLabelTop, kFadeLabelW,
                             kFadeLabelH, 2, false});
    spec.controls.push_back({CT::Momentary, "CutA", "", "A", kPad - 2, cutY, kCutW, kCutH, 2, false, {},
                             {{"hold", "true"}}});
    spec.controls.push_back({CT::HSlider, "Fade", "", "", kPad + kCutW + 4, kFadeTop, right - kPad - 2 * kCutW - 8,
                             kFadeH, 2, false});
    spec.controls.push_back({CT::Momentary, "CutB", "", "B", right - kCutW + 2, cutY, kCutW, kCutH, 2, false, {},
                             {{"hold", "true"}}});
    const bool beside = spec.width > kRackHalfW;
    const int curveY = beside ? kFadeTop + (kFadeH - kCurveH) / 2 : kFadeTop + kFadeH + 4;
    spec.controls.push_back({CT::Knob, "Curve", "", "Curve", beside ? right + kPad : (spec.width - kCurveW) / 2, curveY,
                             kCurveW, kCurveH, 2, false});
    spec.height = std::max(kFadeTop + kFadeH, curveY + kCurveH) + 12;
}

LayoutSpec mixerLayout(int n) {
    using CT = LayoutSpec::ControlType;
    LayoutSpec spec;
    spec.width = n <= kHalfRackMost ? kRackHalfW : kRackFullW;
    std::vector<std::string> sizes;
    for (int k = 2; k <= kVideoMixMostChannels; ++k) sizes.push_back(std::to_string(k));
    spec.controls.push_back({CT::Combo, "", "", "Inputs", kPad, 6, 108, kHeaderH, 2, false,
                             std::move(sizes), {{"reclass", "inputs"}}});
    const int pitch = (spec.width - 2 * kPad) / n;
    for (int k = 1; k <= n; ++k) addChannel(spec, k, kPad + (k - 1) * pitch, pitch);
    addCrossfader(spec);
    return spec;
}

}

void hum_register_layouts_av(Registry& r) {
    r.registerLayoutProvider("av", [](const std::string& genId, const std::string& cls) -> std::string {
        if (genId != "videomix" && !genId.empty()) return {};
        const int n = channelsOf(cls);
        return n > 0 ? toJson(mixerLayout(n)) : std::string();
    });
}

}

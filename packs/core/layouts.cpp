// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include "hum/ParseInt.h"

#include "hum/LayoutSpec.h"
#include "hum/Registry.h"
#include "Matrix/Matrix.h"

namespace hum {
namespace {

inline void addSizeHeader(LayoutSpec& spec, bool panOption) {
    using CT = LayoutSpec::ControlType;
    std::vector<std::string> modes = {"Stereo", "Mono"};
    if (panOption) modes.push_back("Pan");
    spec.controls.push_back({CT::Combo, "", "", "Inputs", 8, 4, 108, 20, 2, false,
                             {"2", "3", "4", "5", "6", "7", "8"}, {{"reclass", "inputs"}}});
    spec.controls.push_back({CT::Combo, "", "", "Mode", 126, 4, 100, 20, 2, false,
                             std::move(modes), {{"reclass", "mode"}}});
    spec.controls.push_back({CT::MiniToggle, "Faders", "", "Faders", 232, 4, 54, 20, 2, false});
}

inline LayoutSpec fileRecorderLayout(const std::string& cls) {
    using CT = LayoutSpec::ControlType;
    LayoutSpec spec;
    const std::string suf = "FileRecorder";
    if (cls.size() < suf.size() || cls.compare(cls.size() - suf.size(), suf.size(), suf) != 0)
        return spec;
    const std::string head = cls.substr(0, cls.size() - suf.size());
    int n = 2;
    if (!head.empty()) {
        n = parseBoundedInt(head);
        if (n < 1 || n > 32) return spec;
    }

    const int pad = 10, rowH = 22, pitch = 26, chW = 118, laneW = 222;
    int y = 8;
    if (!head.empty()) {
        std::vector<std::string> sizes;
        for (int i = 1; i <= 32; ++i) sizes.push_back(std::to_string(i));
        spec.controls.push_back({CT::Combo, "", "", "Tracks", pad, y, 120, 20, 2, false,
                                 std::move(sizes), {{"reclass", "inputs"}}});
        y += 28;
    }
    for (int i = 1; i <= n; ++i) {
        const std::string s = std::to_string(i);
        const int fileW = kRackFullW - 2 * pad - chW - laneW - 16;
        spec.controls.push_back({CT::SoundFile, "File_" + s, "", "File " + s,
                                 pad, y, fileW, rowH, 0, false, {}, {{"pick", "save"}}});
        spec.controls.push_back({CT::IntSpinner, "RequestedChannelCounts_" + s, "", "Ch",
                                 pad + fileW + 8, y, chW, rowH, 0, false});
        spec.controls.push_back({CT::TakeLane, "", "", "", kRackFullW - pad - laneW, y,
                                 laneW, rowH, 0, false, {},
                                 {{"track", s}, {"channels-prefix", "RequestedChannelCounts_"}}});
        y += pitch;
    }
    y += 6;
    spec.controls.push_back({CT::Combo, "PunchMode", "", "Punch", pad, y, 210, rowH, 0, false,
                             {"Manual", "SoundIn Sync", "Timed"}});
    spec.controls.push_back({CT::DoubleSpinner, "RecordDuration", "", "Length",
                             pad + 220, y, 200, rowH, 0, false});
    y += 28;
    spec.controls.push_back({CT::Combo, "FileMode", "", "Mode", pad, y, 210, rowH, 0, false,
                             {"Overwrite", "Append"}});
    spec.controls.push_back({CT::RecordTransport, "", "", "", pad + 220, y, 200, 26, 0, false, {},
                             {{"record", "Record"}}});
    spec.width = kRackFullW;
    spec.height = y + 34;
    return spec;
}

inline LayoutSpec mixerLayout(const std::string& cls) {
    LayoutSpec spec;
    if (cls.size() < 7 || cls.compare(cls.size() - 5, 5, "Mixer") != 0) return spec;
    const char p = cls[0];
    if (p != 'S' && p != 'M' && p != 'P') return spec;
    const std::string mid = cls.substr(1, cls.size() - 6);
    const int n = parseBoundedInt(mid);
    if (n < 1 || n > 8) return spec;
    const bool stereo = (p == 'S');
    const bool pan = (p == 'P');

    addSizeHeader(spec, true);
    spec.width = (n <= 3) ? kRackHalfW : kRackFullW;
    const int kMasterX = 8, kChannelsX = 72, pad = 8;
    const int colW = std::max(kKnobPitch, (spec.width - kChannelsX - pad) / n);
    const int knobY = 50, knobH = kKnobH, top = 32;
    auto column = [&](int x, const std::string& gain, const std::string& mute,
                      const std::string& solo, const std::string& label, int meterCh) {
        const auto grouped = [&](const char* group) {
            return solo.empty() ? std::map<std::string, std::string>{} : std::map<std::string, std::string>{{"group", group}};
        };
        spec.controls.push_back({LayoutSpec::ControlType::MiniToggle, mute, "", "M", x, top, 24, 16, 2, false, {},
                                 grouped("mute")});
        if (!solo.empty())
            spec.controls.push_back({LayoutSpec::ControlType::MiniToggle, solo, "", "S", x + 26, top, 24, 16, 2, false,
                                     {}, grouped("solo")});
        std::map<std::string, std::string> extra;
        if (meterCh >= 0) extra["meter"] = std::to_string(meterCh);
        auto asKnob = extra, asFader = extra;
        asKnob["show-when"] = "Faders=0";
        asFader["show-when"] = "Faders=1";
        spec.controls.push_back({LayoutSpec::ControlType::Knob, gain, "", label, x, knobY,
                                 kKnobW, knobH, 2, false, {}, asKnob});
        spec.controls.push_back({LayoutSpec::ControlType::VSlider, gain, "", label, x, knobY,
                                 kKnobW, knobH, 2, false, {}, asFader});
    };

    column(kMasterX, "MasterGain", "MasterMute", "", "Master", -1);
    const int panY = knobY + knobH + 4;
    for (int k = 0; k < n; ++k) {
        const std::string sfx = stereo ? std::to_string(2 * k + 1) + "-" + std::to_string(2 * k + 2)
                                       : std::to_string(k + 1);
        const int x = kChannelsX + k * colW;
        column(x, "Gain_" + sfx, "Mute_" + sfx, "Solo_" + sfx, sfx, k);
        if (pan)
            spec.controls.push_back({LayoutSpec::ControlType::Knob, "Pan_" + sfx, "", "Pan",
                                     x, panY, kKnobW, knobH, 2, false});
    }
    spec.height = (pan ? panY + knobH : knobY + knobH) + 18;
    return spec;
}

inline LayoutSpec busLayout(const std::string& cls) {
    LayoutSpec spec;
    if (cls.size() < 5 || cls.compare(cls.size() - 3, 3, "Bus") != 0) return spec;
    const char p = cls[0];
    if (p != 'S' && p != 'M') return spec;
    const std::string mid = cls.substr(1, cls.size() - 4);
    if (mid.empty() || mid.find_first_not_of("0123456789") != std::string::npos) return spec;

    addSizeHeader(spec, false);
    spec.width = kRackHalfW;
    spec.height = 30;
    return spec;
}

inline LayoutSpec midiBusLayout(const std::string& cls) {
    LayoutSpec spec;
    if (cls.rfind("Midi", 0) != 0 || cls.size() < 8
        || cls.compare(cls.size() - 3, 3, "Bus") != 0)
        return spec;
    const std::string mid = cls.substr(4, cls.size() - 7);
    if (mid.empty() || mid.find_first_not_of("0123456789") != std::string::npos) return spec;

    spec.controls.push_back({LayoutSpec::ControlType::Combo, "", "", "Inputs", 8, 4, 108, 20, 2,
                             false, {"2", "3", "4", "6", "8"}, {{"reclass", "inputs"}}});
    spec.width = kRackHalfW;
    spec.height = 30;
    return spec;
}

inline LayoutSpec matrixLayout(const std::string& cls) {
    using CT = LayoutSpec::ControlType;
    LayoutSpec spec;
    const auto size = Matrix::sizeOf(cls);
    if (size.ins == 0) return spec;

    std::vector<std::string> sides;
    for (int k = 1; k <= Matrix::kMaxSide; ++k) sides.push_back(std::to_string(k));
    spec.controls.push_back({CT::Combo, "", "", "Inputs", 8, 4, 108, 20, 2, false, sides, {{"reclass", "inputs"}}});
    spec.controls.push_back({CT::Combo, "", "", "Outputs", 124, 4, 116, 20, 2, false, std::move(sides),
                             {{"reclass", "outputs"}}});

    const int x0 = 36, top = 32, pad = 8, minCell = 14, maxCell = 30;
    const int cell = std::clamp((kRackHalfW - x0 - pad) / size.outs, minCell, maxCell);
    const int y0 = top + 16;
    const bool prefixFits = cell >= 22;
    for (int o = 0; o < size.outs; ++o)
        spec.controls.push_back({CT::Label, "", "", (prefixFits ? "O" : "") + std::to_string(o + 1),
                                 x0 + o * cell, top, cell, 14, 0, false});
    for (int i = 0; i < size.ins; ++i) {
        spec.controls.push_back({CT::Label, "", "", "I" + std::to_string(i + 1), 2, y0 + i * cell, 30, cell - 2, 0,
                                 false});
        for (int o = 0; o < size.outs; ++o)
            spec.controls.push_back({CT::MiniToggle, "Gate_" + std::to_string(i + 1) + "_" + std::to_string(o + 1), "",
                                     "", x0 + o * cell, y0 + i * cell, cell - 2, cell - 2, 0, false});
    }
    const int fadeY = y0 + size.ins * cell + 8;
    spec.controls.push_back({CT::Label, "", "", "Fade", 4, fadeY, 30, 22, 0, false});
    spec.controls.push_back({CT::HSlider, "FadeTime", "", "", x0, fadeY, std::max(120, size.outs * cell), 22, 0,
                             false});
    spec.width = kRackHalfW;
    spec.height = fadeY + 30;
    return spec;
}

inline LayoutSpec gainLayout(const std::string& cls) {
    using CT = LayoutSpec::ControlType;
    LayoutSpec spec;
    if (cls != "SGain" && cls != "MGain") return spec;
    spec.controls.push_back({CT::Combo, "", "", "", 8, 4, 96, 20, 2, false,
                             {"Stereo", "Mono"}, {{"reclass", "mode"}}});
    spec.controls.push_back({CT::HSlider, "Gain", "", "Gain", 112, 4, 116, 20, 2, false, {},
                             {{"show-value", "1"}}});
    spec.controls.push_back({CT::LitButton, "Mute", "", "Mute", 234, 4, 51, 20, 2, false, {}, {{"icon", "none"}}});
    spec.controls.push_back({CT::LevelBars, "", "", "", 8, 30, 277, 14, 0, false});
    spec.width = kRackHalfW;
    spec.height = 52;
    return spec;
}

}

void hum_register_layouts_core(Registry& r) {
    r.registerLayoutProvider("core", [](const std::string& genId,
                                          const std::string& cls) -> std::string {
        if (genId.empty() || genId == "mixer")
            if (auto s = mixerLayout(cls); !s.controls.empty()) return toJson(s);
        if (genId.empty() || genId == "bus")
            if (auto s = busLayout(cls); !s.controls.empty()) return toJson(s);
        if (genId.empty() || genId == "midibus")
            if (auto s = midiBusLayout(cls); !s.controls.empty()) return toJson(s);
        if (genId.empty() || genId == "matrix")
            if (auto s = matrixLayout(cls); !s.controls.empty()) return toJson(s);
        if (genId.empty() || genId == "gain")
            if (auto s = gainLayout(cls); !s.controls.empty()) return toJson(s);
        if (genId.empty() || genId == "filerecorder")
            if (auto s = fileRecorderLayout(cls); !s.controls.empty()) return toJson(s);
        return {};
    });
}

}

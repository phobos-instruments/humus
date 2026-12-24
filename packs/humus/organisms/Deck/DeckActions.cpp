// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

#include "Deck.h"
#include "hum/dsp/BeatGrid.h"

namespace hum {

namespace {

constexpr int kHotCues = 8;
constexpr double kMillis = 1000.0;
constexpr const char* kMainCue = "Cue";
constexpr const char* kPlaying = "Active";

std::string cueParam(int cue) { return cue == 0 ? std::string(kMainCue) : "HotCue_" + std::to_string(cue); }

std::string cueName(int cue) { return cue == 0 ? std::string("the cue") : "hot cue " + std::to_string(cue); }

double rounded(double seconds) { return std::round(seconds * kMillis) / kMillis; }

std::string secondsText(double seconds) {
    const auto whole = (long long) std::llround(seconds * kMillis);
    const auto ms = std::to_string(whole % (long long) kMillis);
    return std::to_string(whole / (long long) kMillis) + "." + std::string(3 - ms.size(), '0') + ms + " s";
}

bool cueInRange(int cue, bool mainAllowed) { return cue >= (mainAllowed ? 0 : 1) && cue <= kHotCues; }

}

ActionAnswer Deck::runAction(const std::string& name, const ActionArgs& args, const ActionBox& box) {
    const double rate = playbackSampleRate();
    const auto length = fileLengthSamples();
    const int cue = (int) std::lround(args.number("cue", -1.0));

    if (name == "cues") {
        ActionAnswer a;
        int set = 0;
        a.numbers.push_back({"cue", rounded(std::max(0.0, box.param(kMainCue)) / rate)});
        for (int i = 1; i <= kHotCues; ++i) {
            const double at = box.param(cueParam(i));
            if (at < 0.0) continue;
            a.numbers.push_back({"hot_cue_" + std::to_string(i), rounded(at / rate)});
            ++set;
        }
        a.numbers.push_back({"track_seconds", rounded((double) length / rate)});
        a.said = std::to_string(set) + " of " + std::to_string(kHotCues) + " hot cues set";
        return a;
    }

    if (name == "set_cue") {
        if (length <= 0) return ActionAnswer::refuse("the deck holds no track yet; load one first");
        if (!cueInRange(cue, true)) return ActionAnswer::refuse("`cue` must be 0 for the cue or 1 to 8 for a hot cue");
        const double seconds = args.number("seconds", -1.0);
        double at = seconds * rate;
        if (seconds < 0.0 || at > (double) length)
            return ActionAnswer::refuse("`seconds` must lie inside the track, 0 to " + secondsText((double) length / rate));
        if (args.flag("snap")) {
            const BeatGrid grid{std::max(1.0, box.param("BPM")), (std::int64_t) box.param("GridOffset")};
            at = std::max(0.0, grid.nearestBeatSample(at, rate));
        }
        ActionAnswer a;
        a.setParams.push_back({cueParam(cue), std::floor(at)});
        a.numbers.push_back({"cue", (double) cue});
        a.numbers.push_back({"seconds", rounded(std::floor(at) / rate)});
        a.said = cueName(cue) + " at " + secondsText(std::floor(at) / rate);
        return a;
    }

    if (name == "clear_cue") {
        if (!cueInRange(cue, false)) return ActionAnswer::refuse("`cue` must be a hot cue, 1 to 8");
        ActionAnswer a;
        a.setParams.push_back({cueParam(cue), -1.0});
        a.numbers.push_back({"cue", (double) cue});
        a.said = cueName(cue) + " cleared";
        return a;
    }

    if (name == "jump_to_cue") {
        if (length <= 0) return ActionAnswer::refuse("the deck holds no track yet; load one first");
        if (!cueInRange(cue, true)) return ActionAnswer::refuse("`cue` must be 0 for the cue or 1 to 8 for a hot cue");
        const double at = cue == 0 ? std::max(0.0, box.param(kMainCue)) : box.param(cueParam(cue));
        if (at < 0.0) return ActionAnswer::refuse(cueName(cue) + " is not set; set_cue puts it somewhere");
        requestSeekSamples((std::int64_t) at);
        ActionAnswer a;
        const bool play = args.flag("play", true);
        if (play && box.param(kPlaying) < 0.5) a.setParams.push_back({kPlaying, 1.0});
        a.numbers.push_back({"cue", (double) cue});
        a.numbers.push_back({"seconds", rounded(at / rate)});
        a.said = "jumped to " + cueName(cue) + (play ? ", playing" : "");
        return a;
    }

    return ActionAnswer::unknown(name);
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

#include "Setlist/SetlistFit.h"
#include "Setlist/SetlistPads.h"
#include "Setlist/SetlistSize.h"
#include "common/TapeStretch.h"
#include "hum/dsp/KeyEstimate.h"

namespace hum::setlist {

using Tape = TapeStretch::Tape;

struct Part {
    std::int64_t frames = 0;
    int group = -1;
    double markedBpm = 0.0;
    double heardBpm = 0.0;
    double loopStart = 0.0;
    double loopBeats = 0.0;

    double bpm() const { return markedBpm > 0.0 ? markedBpm : heardBpm; }
};

struct Song {
    std::array<std::shared_ptr<const Tape>, kMaxStems> stems;
    std::array<Part, kMaxStems> parts;
    std::array<std::string, kMaxStems> paths;
    double rate = 0.0;
    std::int64_t frames = 0;
    KeyEstimate key;

    bool loaded(int stem) const { return stem >= 0 && stem < kMaxStems && stems[(std::size_t) stem] != nullptr; }
    bool any() const { return first() >= 0; }
    int first() const {
        for (int s = 0; s < kMaxStems; ++s)
            if (loaded(s)) return s;
        return -1;
    }
    bool together(int a, int b) const {
        return loaded(a) && loaded(b) && parts[(std::size_t) a].group == parts[(std::size_t) b].group;
    }
    const Part& part(int stem) const { return parts[(std::size_t) stem]; }
    double bpm() const { return any() ? part(first()).bpm() : 0.0; }
    double seconds() const { return rate > 0.0 ? (double) frames / rate : 0.0; }
    SongFacts facts(double bpmOverride) const {
        return {bpmOverride > 0.0 ? bpmOverride : bpm(), key.confidence >= kTrustedKey ? key.pitchClass : -1, key.major};
    }
};

using SongPaths = std::array<std::string, kMaxStems>;
using SetPaths = std::array<SongPaths, kMaxSongs>;
using SongRefs = std::array<std::shared_ptr<const Song>, kMaxSongs>;

std::shared_ptr<const Song> readSong(const SongPaths& paths);

}

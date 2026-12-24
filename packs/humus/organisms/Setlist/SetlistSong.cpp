// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Setlist/SetlistSong.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <vector>

#include "Setlist/SetlistLoopFit.h"
#include "Setlist/SetlistTempo.h"
#include "hum/dsp/BeatEstimate.h"
#include "hum/dsp/ClipPlayer.h"
#include "hum/dsp/SliceDetect.h"
#include "hum/dsp/SoundFileBuffer.h"

namespace hum::setlist {

namespace {

constexpr double kListenFrom = 0.25;
constexpr double kListenSeconds = 60.0;
constexpr double kSameRate = 0.5;
constexpr double kSameLengthSeconds = 0.005;

struct Read {
    ClipPcm pcm;
    double rate = 0.0;
    double bpm = 0.0;
};

bool readStem(const std::string& path, Read& out) {
    SoundBytes bytes;
    SoundFileInfo info;
    if (path.empty() || !loadSoundBytes(path, bytes, info) || bytes.empty()) return false;
    out.pcm.channels = std::move(bytes.channels);
    out.rate = bytes.sampleRate > 0.0 ? bytes.sampleRate : kDefaultSampleRate;
    out.bpm = info.tempoBpm;
    return true;
}

Tape stereoOf(const ClipPcm& pcm, std::int64_t frames) {
    Tape tape;
    for (std::size_t c = 0; c < tape.size(); ++c) {
        const auto& src = pcm.channels[std::min(c, pcm.channels.size() - 1)];
        tape[c].assign((std::size_t) frames, 0.0f);
        std::copy(src.begin(), src.begin() + std::min<std::int64_t>((std::int64_t) src.size(), frames), tape[c].begin());
    }
    return tape;
}

std::vector<float> monoOf(const Song& song, int group, std::int64_t from, std::int64_t count) {
    std::vector<float> mono((std::size_t) count, 0.0f);
    for (int s = 0; s < kMaxStems; ++s) {
        if (!song.loaded(s) || song.part(s).group != group) continue;
        for (const auto& ch : *song.stems[(std::size_t) s]) {
            const auto n = std::min<std::int64_t>(count, (std::int64_t) ch.size() - from);
            for (std::int64_t i = 0; i < n; ++i) mono[(std::size_t) i] += ch[(std::size_t) (from + i)];
        }
    }
    return mono;
}

std::vector<Hit> hitsIn(const std::vector<float>& mono, double rate) {
    std::vector<Hit> hits;
    for (const auto& o : detectSliceOnsets(mono.data(), (int) mono.size(), rate))
        if (o.pos > 0) hits.push_back({(double) o.pos / rate, (double) o.strength});
    return hits;
}

double firstSound(const std::vector<float>& mono, double rate) {
    float peak = 0.0f;
    for (const float v : mono) peak = std::max(peak, std::abs(v));
    for (std::size_t i = 0; i < mono.size(); ++i)
        if (std::abs(mono[i]) >= kSoundFloor * peak) return (double) i / rate;
    return 0.0;
}

void groupBySize(Song& song) {
    const auto close = (std::int64_t) std::llround(kSameLengthSeconds * song.rate);
    for (int s = 0; s < kMaxStems; ++s) {
        if (!song.loaded(s)) continue;
        auto& part = song.parts[(std::size_t) s];
        part.group = s;
        for (int t = 0; t < s; ++t)
            if (song.loaded(t) && std::abs(song.part(t).frames - part.frames) <= close) {
                part.group = song.part(t).group;
                break;
            }
    }
}

double markedIn(const Song& song, int group) {
    for (int s = 0; s < kMaxStems; ++s)
        if (song.loaded(s) && song.part(s).group == group && song.part(s).markedBpm > 0.0) return song.part(s).markedBpm;
    return 0.0;
}

Part heardIn(const Song& song, int group, KeyEstimate& key) {
    Part out = song.part(group);
    out.markedBpm = markedIn(song, group);
    const auto frames = out.frames;
    const double seconds = song.rate > 0.0 ? (double) frames / song.rate : 0.0;
    if (seconds <= kFitSeconds) {
        const auto mono = monoOf(song, group, 0, frames);
        const double heard = estimateBeat(mono.data(), frames, song.rate).bpm;
        const auto found = fitLoop(hitsIn(mono, song.rate), firstSound(mono, song.rate), seconds,
                                   out.markedBpm > 0.0 ? out.markedBpm : heard);
        out.heardBpm = found.bpm;
        out.loopStart = found.start;
        out.loopBeats = found.beats;
        key = estimateKey(mono.data(), frames, song.rate);
        return out;
    }
    const auto from = (std::int64_t) ((double) frames * kListenFrom);
    const auto count = std::min<std::int64_t>(frames - from, (std::int64_t) (kListenSeconds * song.rate));
    if (count <= 0) return out;
    const auto mono = monoOf(song, group, from, count);
    out.heardBpm = loopBpm(seconds, estimateBeat(mono.data(), count, song.rate).bpm);
    key = estimateKey(mono.data(), count, song.rate);
    return out;
}

void listen(Song& song) {
    groupBySize(song);
    for (int s = 0; s < kMaxStems; ++s) {
        if (!song.loaded(s) || song.part(s).group != s) continue;
        KeyEstimate key;
        const auto heard = heardIn(song, s, key);
        if (s == song.first()) song.key = key;
        for (auto& part : song.parts)
            if (part.group == s) {
                part.markedBpm = heard.markedBpm;
                part.heardBpm = heard.heardBpm;
                part.loopStart = heard.loopStart;
                part.loopBeats = heard.loopBeats;
            }
    }
}

}

std::shared_ptr<const Song> readSong(const SongPaths& paths) {
    auto song = std::make_shared<Song>();
    song->paths = paths;
    std::array<Read, kMaxStems> reads;
    std::array<bool, kMaxStems> ok{};
    for (int s = 0; s < kMaxStems; ++s) {
        ok[(std::size_t) s] = readStem(paths[(std::size_t) s], reads[(std::size_t) s]);
        if (!ok[(std::size_t) s]) continue;
        auto& r = reads[(std::size_t) s];
        if (song->rate <= 0.0) song->rate = r.rate;
        if (std::abs(r.rate - song->rate) > kSameRate) r.pcm = resampledPcm(r.pcm, r.rate, song->rate);
        song->parts[(std::size_t) s].frames = r.pcm.length();
        song->parts[(std::size_t) s].markedBpm = r.bpm;
        song->frames = std::max(song->frames, r.pcm.length());
    }
    if (song->frames <= 0) return nullptr;
    for (int s = 0; s < kMaxStems; ++s)
        if (ok[(std::size_t) s])
            song->stems[(std::size_t) s] = std::make_shared<const Tape>(stereoOf(reads[(std::size_t) s].pcm, song->parts[(std::size_t) s].frames));
    listen(*song);
    return song;
}

}

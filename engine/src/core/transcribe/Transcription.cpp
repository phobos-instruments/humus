// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/transcribe/Transcription.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>

#include "core/transcribe/ChordNames.h"
#include "hum/Pattern.h"
#include "hum/dsp/BeatEstimate.h"
#include "hum/dsp/ChordTrack.h"
#include "hum/dsp/MelodyTrace.h"

namespace hum::transcribe {

namespace {

constexpr double kSecondsPerMinute = 60.0;
constexpr double kOnTheStartSeconds = 0.05;
constexpr double kChordFloor = 0.3;
constexpr double kSoundingLevel = 0.25;
constexpr double kSoundingShare = 0.5;
constexpr int kChordFrameLagHops = 2;
constexpr int kLeastChordClasses = 2;

struct Grid {
    double tempo = 0.0, beatZero = 0.0;
    TempoFrom from = TempoFrom::Assumed;
    double beatSeconds() const { return kSecondsPerMinute / tempo; }
    double ticksPerSecond() const { return tempo / kSecondsPerMinute * Pattern::kTicksPerBeat; }
};

struct ChordFrame {
    double seconds = 0.0, level = 0.0;
    std::vector<ChordVoice> voices;
};

struct BeatHeard {
    std::map<int, double> salience;
    int frames = 0, sounding = 0;
};

Grid gridOf(const std::vector<float>& mono, double sampleRate, const Options& options) {
    Grid g;
    g.tempo = options.fallbackTempo;
    if (options.tempo > 0.0) {
        g.tempo = options.tempo;
        g.from = TempoFrom::Given;
        return g;
    }
    const auto heard = estimateBeat(mono.data(), (std::int64_t) mono.size(), sampleRate);
    if (heard.confidence <= 0.0 || heard.bpm <= 0.0) return g;
    g.tempo = heard.bpm;
    g.from = TempoFrom::Heard;
    const double first = std::fmod((double) heard.offsetSamples / sampleRate, g.beatSeconds());
    g.beatZero = first < kOnTheStartSeconds ? first : first - g.beatSeconds();
    return g;
}

std::vector<NoteEvent> snapped(const std::vector<NoteEvent>& notes, double gridBeats) {
    const double step = gridBeats * Pattern::kTicksPerBeat;
    std::vector<NoteEvent> out;
    for (auto n : notes) {
        if (step >= 1.0) {
            const auto onGrid = [step](double tick) { return (int) std::lround(std::round(tick / step) * step); };
            const int start = onGrid(n.tick), end = onGrid(n.tick + n.lengthTicks);
            n.tick = start;
            n.lengthTicks = std::max((int) std::lround(step), end - start);
        }
        if (!out.empty() && out.back().tick == n.tick) {
            if (n.lengthTicks > out.back().lengthTicks) out.back() = n;
            continue;
        }
        if (!out.empty()) out.back().lengthTicks = std::max(1, std::min(out.back().lengthTicks, n.tick - out.back().tick));
        out.push_back(n);
    }
    return out;
}

std::vector<NoteEvent> melodyOf(const std::vector<float>& mono, double sampleRate, const Grid& g, const Options& o,
                                const std::function<bool()>& abandon) {
    const auto watch = [&abandon](double) { return !(abandon && abandon()); };
    const auto traced = melodytrace::trace(mono.data(), (int) mono.size(), sampleRate, g.ticksPerSecond(), watch);
    const int shift = (int) std::lround(-g.beatZero * g.ticksPerSecond());
    std::vector<NoteEvent> kept;
    for (auto n : traced) {
        if (n.pitch < o.lowNote || n.pitch > o.highNote) continue;
        n.tick = std::max(0, n.tick + shift);
        kept.push_back(n);
    }
    return snapped(kept, o.gridBeats);
}

std::vector<ChordFrame> chordFrames(const std::vector<float>& mono, double sampleRate, const Options& o,
                                    const std::function<bool()>& abandon) {
    ChordTracker tracker;
    tracker.prepare(sampleRate);
    tracker.setRange(o.lowNote, o.highNote);
    tracker.setVoices(o.chordVoices);
    const auto hop = (std::size_t) ChordTracker::hopSamples();
    std::vector<ChordFrame> out;
    for (std::size_t at = 0; at < mono.size(); at += hop) {
        if (abandon && abandon()) return {};
        const auto take = std::min(hop, mono.size() - at);
        const int fresh = tracker.push(mono.data() + at, (int) take);
        const double seconds = ((double) (at + take) - (double) (kChordFrameLagHops * hop)) / sampleRate;
        for (int f = 0; f < fresh; ++f) out.push_back({seconds, tracker.level(), tracker.voices()});
    }
    return out;
}

std::vector<BeatHeard> beatsOf(const std::vector<ChordFrame>& frames, const Grid& g) {
    double loudest = 0.0;
    for (const auto& f : frames) loudest = std::max(loudest, f.level);
    std::vector<BeatHeard> beats;
    for (const auto& f : frames) {
        const double b = std::floor((f.seconds - g.beatZero) / g.beatSeconds());
        if (b < 0.0) continue;
        if ((std::size_t) b >= beats.size()) beats.resize((std::size_t) b + 1);
        auto& beat = beats[(std::size_t) b];
        ++beat.frames;
        if (f.level < kSoundingLevel * loudest) continue;
        ++beat.sounding;
        for (const auto& v : f.voices) beat.salience[v.note] += v.salience;
    }
    return beats;
}

std::vector<int> notesOf(const BeatHeard& beat, int voices) {
    std::vector<std::pair<double, int>> ranked;
    for (const auto& [note, s] : beat.salience) ranked.emplace_back(s, note);
    std::sort(ranked.rbegin(), ranked.rend());
    std::vector<int> notes;
    for (const auto& [s, note] : ranked)
        if (s >= kChordFloor * ranked.front().first && (int) notes.size() < voices) notes.push_back(note);
    std::sort(notes.begin(), notes.end());
    return notes;
}

std::vector<Chord> chordsOf(const std::vector<ChordFrame>& frames, const Grid& g, int voices) {
    const auto beats = beatsOf(frames, g);
    std::vector<Chord> out;
    for (std::size_t i = 0; i < beats.size(); ++i) {
        const auto& beat = beats[i];
        if (beat.sounding == 0 || beat.sounding < kSoundingShare * beat.frames) continue;
        const auto notes = notesOf(beat, voices);
        const auto classes = pitchClassesOf(notes);
        if (pitchClassCount(classes) < kLeastChordClasses) continue;
        if (!out.empty() && out.back().beat + out.back().beats == (int) i && pitchClassesOf(out.back().notes) == classes) {
            ++out.back().beats;
            continue;
        }
        out.push_back({(int) i, 1, notes, chordName(notes)});
    }
    return out;
}

}

Transcription transcribe(const std::vector<float>& mono, double sampleRate, const Options& options,
                         const std::function<bool()>& abandon) {
    Transcription out;
    if (mono.empty() || sampleRate <= 0.0) return out;
    const auto grid = gridOf(mono, sampleRate, options);
    out.tempo = grid.tempo;
    out.tempoFrom = grid.from;
    out.beatZeroSeconds = grid.beatZero;
    out.key = estimateKey(mono.data(), (std::int64_t) mono.size(), sampleRate);
    out.melody = melodyOf(mono, sampleRate, grid, options, abandon);
    if (abandon && abandon()) return out;
    out.chords = chordsOf(chordFrames(mono, sampleRate, options, abandon), grid, options.chordVoices);
    return out;
}

}

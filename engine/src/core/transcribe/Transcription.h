// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "hum/PatternMatrix.h"
#include "hum/dsp/KeyEstimate.h"

namespace hum::transcribe {

inline constexpr int kLowestNote = 24, kHighestNote = 96;
inline constexpr int kDefaultChordVoices = 4;

struct Options {
    double tempo = 0.0;
    double fallbackTempo = 120.0;
    int lowNote = kLowestNote, highNote = kHighestNote;
    double gridBeats = 0.25;
    int chordVoices = kDefaultChordVoices;
};

enum class TempoFrom { Given, Heard, Assumed };

struct Chord {
    int beat = 0, beats = 0;
    std::vector<int> notes;
    std::string name;
};

struct Transcription {
    double tempo = 0.0;
    TempoFrom tempoFrom = TempoFrom::Assumed;
    double beatZeroSeconds = 0.0;
    KeyEstimate key;
    std::vector<NoteEvent> melody;
    std::vector<Chord> chords;
};

Transcription transcribe(const std::vector<float>& mono, double sampleRate, const Options& options,
                         const std::function<bool()>& abandon = {});

}

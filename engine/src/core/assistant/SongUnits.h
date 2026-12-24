// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cctype>
#include <cmath>
#include <optional>
#include <string>

#include "hum/Pattern.h"
#include "hum/dsp/DspMath.h"
#include "io/MeterMap.h"

namespace hum::songunits {

constexpr int kFirstBar = 1;
constexpr int kMiddleCOctave = 4;
constexpr int kMiddleC = 60;
constexpr int kSemitonesPerOctave = 12;
constexpr int kHighestPitch = kMidiMax;

inline double beatOfBar(const MeterMap& meter, double bar) {
    const double whole = std::floor(bar);
    const int index = (int) whole - kFirstBar;
    const double start = meter.barStart(index);
    return start + (bar - whole) * (meter.barStart(index + 1) - start);
}

inline double secondsOfBar(const MeterMap& meter, double bpm, double bar) {
    return beatOfBar(meter, bar) * kSecondsPerMinute / bpm;
}

template <typename BpmAt>
double secondsOfBeatAlong(const BpmAt& bpmAt, double beat) {
    const double step = 1.0 / Pattern::kTicksPerBeat;
    const auto whole = (long long) std::floor(beat / step);
    double seconds = 0.0;
    for (long long i = 0; i < whole; ++i) seconds += step * kSecondsPerMinute / bpmAt(((double) i + 0.5) * step);
    const double rest = beat - (double) whole * step;
    if (rest > 0.0) seconds += rest * kSecondsPerMinute / bpmAt((double) whole * step + rest / 2.0);
    return seconds;
}

inline double barOfBeat(const MeterMap& meter, double beat) {
    const int index = meter.barAt(beat);
    const double start = meter.barStart(index);
    const double length = meter.barStart(index + 1) - start;
    return kFirstBar + index + (length > 0.0 ? (beat - start) / length : 0.0);
}

inline int ticksOfBeats(double beats) { return (int) std::lround(beats * Pattern::kTicksPerBeat); }

inline double beatsOfTicks(int ticks) { return (double) ticks / Pattern::kTicksPerBeat; }

inline int semitoneOfLetter(char letter) {
    switch (std::toupper((unsigned char) letter)) {
        case 'C': return 0;
        case 'D': return 2;
        case 'E': return 4;
        case 'F': return 5;
        case 'G': return 7;
        case 'A': return 9;
        case 'B': return 11;
        default: return -1;
    }
}

inline std::optional<int> wholeNumber(const std::string& text) {
    if (text.empty()) return std::nullopt;
    size_t i = text[0] == '-' ? 1 : 0;
    if (i == text.size()) return std::nullopt;
    int value = 0;
    for (; i < text.size(); ++i) {
        if (!std::isdigit((unsigned char) text[i]) || value > kHighestPitch * 10) return std::nullopt;
        value = value * 10 + (text[i] - '0');
    }
    return text[0] == '-' ? -value : value;
}

inline std::optional<int> pitchOf(const std::string& text) {
    if (const auto n = wholeNumber(text)) {
        if (*n < 0 || *n > kHighestPitch) return std::nullopt;
        return n;
    }
    if (text.empty()) return std::nullopt;
    int semitone = semitoneOfLetter(text[0]);
    if (semitone < 0) return std::nullopt;
    size_t i = 1;
    for (; i < text.size() && (text[i] == '#' || text[i] == 'b'); ++i) semitone += text[i] == '#' ? 1 : -1;
    const auto octave = wholeNumber(text.substr(i));
    if (!octave) return std::nullopt;
    const int pitch = kMiddleC + (*octave - kMiddleCOctave) * kSemitonesPerOctave + semitone;
    if (pitch < 0 || pitch > kHighestPitch) return std::nullopt;
    return pitch;
}

inline std::string nameOfPitch(int pitch) {
    static const char* const names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const int octave = (int) std::floor((double) pitch / kSemitonesPerOctave) - 1;
    const int semitone = ((pitch % kSemitonesPerOctave) + kSemitonesPerOctave) % kSemitonesPerOctave;
    return std::string(names[semitone]) + std::to_string(octave);
}

}

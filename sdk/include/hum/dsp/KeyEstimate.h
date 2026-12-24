// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#include "hum/dsp/DspMath.h"
#include "hum/dsp/FftFrame.h"

namespace hum {

inline constexpr int kPitchClasses = 12;

inline const char* pitchClassName(int note) {
    static const char* kNames[kPitchClasses] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return kNames[((note % kPitchClasses) + kPitchClasses) % kPitchClasses];
}

struct KeyEstimate {
    int    pitchClass = -1;
    bool   major = true;
    double confidence = 0.0;
    std::string name;
    std::string camelot;
};

namespace keyestimate {

inline constexpr int kFrame = 8192;
inline constexpr int kHop = kFrame / 2;
inline constexpr double kLowestHz = 50.0;
inline constexpr double kHighestHz = 5000.0;

using Profile = std::array<double, kPitchClasses>;
inline const Profile kMajor = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
inline const Profile kMinor = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
inline const char* const kCamelotMajor[kPitchClasses] = {"8B", "3B", "10B", "5B", "12B", "7B",
                                                         "2B", "9B", "4B",  "11B", "6B", "1B"};
inline const char* const kCamelotMinor[kPitchClasses] = {"5A", "12A", "7A", "2A", "9A", "4A",
                                                         "11A", "6A", "1A", "8A", "3A", "10A"};

inline double correlate(const Profile& prof, const std::vector<double>& chroma, int rot) {
    double mp = 0, mc = 0;
    for (int i = 0; i < kPitchClasses; ++i) {
        mp += prof[(std::size_t) i];
        mc += chroma[(std::size_t) i];
    }
    mp /= kPitchClasses;
    mc /= kPitchClasses;
    double num = 0, dp = 0, dc = 0;
    for (int i = 0; i < kPitchClasses; ++i) {
        const double p = prof[(std::size_t) ((i + rot) % kPitchClasses)] - mp;
        const double c = chroma[(std::size_t) i] - mc;
        num += p * c;
        dp += p * p;
        dc += c * c;
    }
    return (dp > 0 && dc > 0) ? num / std::sqrt(dp * dc) : 0.0;
}

}

inline int camelotNumber(int pitchClass, bool major) {
    const char* code = major ? keyestimate::kCamelotMajor[((pitchClass % kPitchClasses) + kPitchClasses) % kPitchClasses]
                             : keyestimate::kCamelotMinor[((pitchClass % kPitchClasses) + kPitchClasses) % kPitchClasses];
    return std::atoi(code);
}

inline KeyEstimate estimateKey(const float* mono, std::int64_t length, double sampleRate) {
    using namespace keyestimate;
    KeyEstimate est;
    if (mono == nullptr || sampleRate <= 0.0 || length < (std::int64_t) sampleRate) return est;
    FftFrame fft;
    fft.prepare(kFrame);
    std::vector<double> chroma(kPitchClasses, 0.0);
    for (std::int64_t s0 = 0; s0 + kFrame <= length; s0 += kHop) {
        fft.measure(mono + s0);
        const auto& mag = fft.magnitudes();
        for (int b = 1; b < kFrame / 2; ++b) {
            const double freq = (double) b * sampleRate / kFrame;
            if (freq < kLowestHz || freq > kHighestHz) continue;
            const int pc = ((int) std::lround(hzToMidi(freq)) % kPitchClasses + kPitchClasses) % kPitchClasses;
            chroma[(std::size_t) pc] += mag[(std::size_t) b];
        }
    }
    double total = 0;
    for (double v : chroma) total += v;
    if (total <= 0.0) return est;
    double best = -2.0;
    for (int root = 0; root < kPitchClasses; ++root) {
        if (const double c = correlate(kMajor, chroma, root); c > best) {
            best = c;
            est.pitchClass = root;
            est.major = true;
        }
        if (const double c = correlate(kMinor, chroma, root); c > best) {
            best = c;
            est.pitchClass = root;
            est.major = false;
        }
    }
    est.confidence = best;
    const int pc = est.pitchClass;
    est.name = std::string(pitchClassName(pc)) + (est.major ? " major" : " minor");
    est.camelot = est.major ? kCamelotMajor[pc] : kCamelotMinor[pc];
    return est;
}

}

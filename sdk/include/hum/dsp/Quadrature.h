// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <cmath>
#include <cstddef>

#include "hum/dsp/DspMath.h"

namespace hum {

class QuadraturePair {
public:
    struct Sample {
        double inPhase = 0.0;
        double quadrature = 0.0;
    };

    void reset() {
        for (auto& s : inPhasePath_) s = {s.a2};
        for (auto& s : quadraturePath_) s = {s.a2};
        delayed_ = 0.0;
    }

    Sample process(double x) {
        double i = x, q = x;
        for (auto& s : inPhasePath_) i = s.process(i);
        for (auto& s : quadraturePath_) q = s.process(q);
        const Sample out{i, delayed_};
        delayed_ = q;
        return out;
    }

private:
    struct Section {
        double a2 = 0.0;
        double x1 = 0.0, x2 = 0.0, y1 = 0.0, y2 = 0.0;

        double process(double x) {
            const double y = a2 * (x + y2) - x2;
            x2 = x1;
            x1 = x;
            y2 = y1;
            y1 = y;
            return y;
        }
    };

    static constexpr Section section(double a) { return Section{a * a}; }

    std::array<Section, 4> inPhasePath_{section(0.4021921162426), section(0.8561710882420), section(0.9722909545651),
                                        section(0.9952884791278)};
    std::array<Section, 4> quadraturePath_{section(0.6923878), section(0.9360654322959), section(0.9882295226860),
                                           section(0.9987488452737)};
    double delayed_ = 0.0;
};

class ShiftOscillator {
public:
    void prepare(double sampleRate) { sampleRate_ = sampleRate > 0.0 ? sampleRate : kDefaultSampleRate; }
    void reset() { phase_ = 0.0; }

    void advance(double hz) {
        phase_ += 2.0 * kPi * hz / sampleRate_;
        phase_ -= 2.0 * kPi * std::floor(phase_ / (2.0 * kPi));
    }

    double cosine() const { return std::cos(phase_); }
    double sine() const { return std::sin(phase_); }

private:
    double sampleRate_ = kDefaultSampleRate;
    double phase_ = 0.0;
};

inline double shiftedUp(const QuadraturePair::Sample& s, double cosine, double sine) {
    return s.inPhase * cosine - s.quadrature * sine;
}

inline double shiftedDown(const QuadraturePair::Sample& s, double cosine, double sine) {
    return s.inPhase * cosine + s.quadrature * sine;
}

}

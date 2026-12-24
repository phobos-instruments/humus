// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>

#include "hum/Organism.h"
#include "hum/caps/Cues.h"
#include "hum/caps/Midi.h"
#include "hum/dsp/Mailbox.h"

namespace hum {

class Director : public Organism, public MidiNode, public CueSource {
public:
    static constexpr const char* kCuesParam = "Cues";
    static constexpr const char* kGoParam = "Go";
    static constexpr const char* kBackParam = "Back";
    static constexpr const char* kStopParam = "Stop";
    static constexpr std::size_t kEventSlots = 128;

    int numAudioInputs() const override { return 0; }
    int numAudioOutputs() const override { return 0; }
    void prepare(double sampleRate, int) override { sampleRate_ = sampleRate; }
    void process(const float* const*, int, float* const*, int, int, const Transport&) override;

    int numMidiInputs() const override { return 1; }
    int numMidiOutputs() const override { return 0; }
    void deliverMidi(int port, const MidiEvent* events, int count) override;
    int collectMidi(int, MidiEvent*, int) override { return 0; }

    const char* cueListParam() const override { return kCuesParam; }
    int takeCueEvents(Event* out, int capacity) override;

private:
    void postOnRise(const char* param, bool& was, Press press);

    Mailbox<Event, kEventSlots> events_;
    bool goWas_ = false;
    bool backWas_ = false;
    bool stopWas_ = false;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Director/Director.h"

namespace hum {

namespace {
constexpr unsigned char kStatusMask = 0xF0;
constexpr unsigned char kNoteOn = 0x90;
}

void Director::process(const float* const*, int, float* const*, int, int, const Transport&) {
    postOnRise(kGoParam, goWas_, Press::Go);
    postOnRise(kBackParam, backWas_, Press::Back);
    postOnRise(kStopParam, stopWas_, Press::Stop);
}

void Director::postOnRise(const char* param, bool& was, Press press) {
    const bool down = params.get(param, 0.0) >= 0.5;
    if (down && !was) events_.post({press, -1});
    was = down;
}

void Director::deliverMidi(int port, const MidiEvent* events, int count) {
    if (port != 0) return;
    for (int i = 0; i < count; ++i) {
        const auto& e = events[i];
        if (e.size >= 3 && (e.data[0] & kStatusMask) == kNoteOn && e.data[2] > 0)
            events_.post({Press::Note, e.data[1]});
    }
}

int Director::takeCueEvents(Event* out, int capacity) {
    int n = 0;
    while (n < capacity && events_.take(out[n])) ++n;
    return n;
}

}

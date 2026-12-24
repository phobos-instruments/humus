// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>

#include "hum/caps/Midi.h"

namespace hum::setlist {

inline constexpr int kPadRows = 8;
inline constexpr int kPadCols = 8;
inline constexpr int kTopButtons = 8;
inline constexpr int kLamps = kPadRows * kPadCols + kPadRows + kTopButtons;

enum class PadLayout { Programmer = 0, Classic = 1 };

enum class Hue { Off, Grey, White, Red, Orange, Yellow, Green, Cyan, Blue, Purple };

struct Lamp {
    Hue hue = Hue::Off;
    bool dim = false;
    bool flash = false;
    bool operator==(const Lamp& o) const { return hue == o.hue && dim == o.dim && flash == o.flash; }
    bool operator!=(const Lamp& o) const { return !(*this == o); }
};

enum class PadKind { Cell, Song, Top };

struct Pad {
    PadKind kind = PadKind::Cell;
    int row = 0, col = 0;
};

bool padPressed(PadLayout layout, const MidiEvent& e, Pad& out);
int lampMessages(PadLayout layout, const Pad& at, const Lamp& lamp, MidiEvent* out);
int greeting(PadLayout layout, MidiEvent* out, int capacity);

int lampIndex(const Pad& p);
Pad padAt(int index);

class LampBoard {
public:
    static constexpr int kMostMessagesPerLamp = 2;

    std::array<Lamp, kLamps> want{};

    int flush(PadLayout layout, MidiEvent* out, int capacity);
    void forget() { known_ = false; }

private:
    std::array<Lamp, kLamps> shown_{};
    std::array<bool, kLamps> stale_{};
    bool known_ = false;
    bool greeted_ = false;
    int next_ = 0;
    PadLayout layout_ = PadLayout::Programmer;
};

}

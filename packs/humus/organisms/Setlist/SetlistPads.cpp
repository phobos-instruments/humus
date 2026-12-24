// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Setlist/SetlistPads.h"

#include <cstddef>

namespace hum::setlist {

namespace {

constexpr unsigned char kNoteOn = 0x90;
constexpr unsigned char kControl = 0xB0;
constexpr unsigned char kStatusMask = 0xF0;
constexpr unsigned char kFlashChannel = 1;

constexpr int kRowStride = 10;
constexpr int kSideColumn = 9;
constexpr int kTopFirst = 91;

constexpr int kClassicRowStride = 16;
constexpr int kClassicSide = 8;
constexpr int kClassicTopFirst = 104;
constexpr unsigned char kClassicSteady = 12;
constexpr unsigned char kClassicFlashing = 8;
constexpr unsigned char kClassicGreenShift = 16;
constexpr unsigned char kClassicFlashOn = 40;

struct Shade {
    unsigned char bright, dim;
};

constexpr std::array<Shade, 10> kPalette{{
    {0, 0}, {2, 1}, {3, 1}, {5, 7}, {9, 11}, {13, 15}, {21, 23}, {37, 39}, {45, 47}, {53, 55},
}};

struct Mix {
    unsigned char red, green;
};

constexpr std::array<Mix, 10> kClassicBright{{
    {0, 0}, {1, 1}, {3, 3}, {3, 0}, {3, 2}, {2, 3}, {0, 3}, {0, 3}, {0, 3}, {3, 0},
}};

unsigned char programmerColour(const Lamp& lamp, bool dim) {
    const auto& s = kPalette[(std::size_t) lamp.hue];
    return dim ? s.dim : s.bright;
}

unsigned char classicColour(const Lamp& lamp, bool flashing) {
    const auto m = kClassicBright[(std::size_t) lamp.hue];
    const auto red = (unsigned char) (lamp.dim && m.red > 1 ? 1 : m.red);
    const auto green = (unsigned char) (lamp.dim && m.green > 1 ? 1 : m.green);
    return (unsigned char) (red + kClassicGreenShift * green + (flashing ? kClassicFlashing : kClassicSteady));
}

MidiEvent message(unsigned char status, int number, unsigned char value) {
    MidiEvent e;
    e.data[0] = status;
    e.data[1] = (unsigned char) number;
    e.data[2] = value;
    e.size = 3;
    return e;
}

bool readProgrammer(int number, bool control, Pad& out) {
    if (control && number >= kTopFirst && number < kTopFirst + kTopButtons) {
        out = {PadKind::Top, 0, number - kTopFirst};
        return true;
    }
    const int row = kPadRows - number / kRowStride, col = number % kRowStride - 1;
    if (row < 0 || row >= kPadRows) return false;
    if (col == kSideColumn - 1) {
        out = {PadKind::Song, row, 0};
        return true;
    }
    if (col < 0 || col >= kPadCols) return false;
    out = {PadKind::Cell, row, col};
    return true;
}

bool readClassic(int number, bool control, Pad& out) {
    if (control) {
        if (number < kClassicTopFirst || number >= kClassicTopFirst + kTopButtons) return false;
        out = {PadKind::Top, 0, number - kClassicTopFirst};
        return true;
    }
    const int row = number / kClassicRowStride, col = number % kClassicRowStride;
    if (row >= kPadRows) return false;
    if (col == kClassicSide) {
        out = {PadKind::Song, row, 0};
        return true;
    }
    if (col >= kPadCols) return false;
    out = {PadKind::Cell, row, col};
    return true;
}

int programmerNumber(const Pad& at) {
    switch (at.kind) {
        case PadKind::Cell: return (kPadRows - at.row) * kRowStride + at.col + 1;
        case PadKind::Song: return (kPadRows - at.row) * kRowStride + kSideColumn;
        case PadKind::Top: return kTopFirst + at.col;
    }
    return 0;
}

int classicNumber(const Pad& at) {
    switch (at.kind) {
        case PadKind::Cell: return at.row * kClassicRowStride + at.col;
        case PadKind::Song: return at.row * kClassicRowStride + kClassicSide;
        case PadKind::Top: return kClassicTopFirst + at.col;
    }
    return 0;
}

}

bool padPressed(PadLayout layout, const MidiEvent& e, Pad& out) {
    if (e.size < 3 || e.data[2] == 0) return false;
    const unsigned char status = e.data[0] & kStatusMask;
    if (status != kNoteOn && status != kControl) return false;
    const bool control = status == kControl;
    return layout == PadLayout::Classic ? readClassic(e.data[1], control, out)
                                        : readProgrammer(e.data[1], control, out);
}

int lampMessages(PadLayout layout, const Pad& at, const Lamp& lamp, MidiEvent* out) {
    const unsigned char status = at.kind == PadKind::Cell || (layout == PadLayout::Classic && at.kind == PadKind::Song)
                                     ? kNoteOn : kControl;
    if (layout == PadLayout::Classic) {
        out[0] = message(status, classicNumber(at), classicColour(lamp, lamp.flash));
        return 1;
    }
    const int number = programmerNumber(at);
    if (!lamp.flash) {
        out[0] = message(status, number, programmerColour(lamp, lamp.dim));
        return 1;
    }
    out[0] = message(status, number, programmerColour(lamp, true));
    out[1] = message((unsigned char) (status | kFlashChannel), number, programmerColour(lamp, false));
    return 2;
}

int greeting(PadLayout layout, MidiEvent* out, int capacity) {
    if (layout != PadLayout::Classic || capacity < 1) return 0;
    out[0] = message(kControl, 0, kClassicFlashOn);
    return 1;
}

int lampIndex(const Pad& p) {
    switch (p.kind) {
        case PadKind::Cell: return p.row * kPadCols + p.col;
        case PadKind::Song: return kPadRows * kPadCols + p.row;
        case PadKind::Top: return kPadRows * kPadCols + kPadRows + p.col;
    }
    return 0;
}

Pad padAt(int index) {
    if (index < kPadRows * kPadCols) return {PadKind::Cell, index / kPadCols, index % kPadCols};
    index -= kPadRows * kPadCols;
    if (index < kPadRows) return {PadKind::Song, index, 0};
    return {PadKind::Top, 0, index - kPadRows};
}

int LampBoard::flush(PadLayout layout, MidiEvent* out, int capacity) {
    int n = 0;
    if (!known_ || layout != layout_) {
        known_ = true;
        greeted_ = false;
        layout_ = layout;
        next_ = 0;
        stale_.fill(true);
    }
    if (!greeted_) {
        n += greeting(layout, out, capacity);
        greeted_ = true;
    }
    for (int scanned = 0; scanned < kLamps && n + kMostMessagesPerLamp <= capacity; ++scanned) {
        const int i = (next_ + scanned) % kLamps;
        if (!stale_[(std::size_t) i] && want[(std::size_t) i] == shown_[(std::size_t) i]) continue;
        n += lampMessages(layout, padAt(i), want[(std::size_t) i], out + n);
        shown_[(std::size_t) i] = want[(std::size_t) i];
        stale_[(std::size_t) i] = false;
        next_ = (i + 1) % kLamps;
    }
    return n;
}

}

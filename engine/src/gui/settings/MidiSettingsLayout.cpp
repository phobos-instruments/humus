// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <algorithm>

#include "gui/settings/MidiSettingsView.h"
#include "gui/sheet/SheetCard.h"
#include "gui/sheet/WrappedText.h"

namespace hum {

namespace {

constexpr int kPortsTop = 8;
constexpr int kNoteGap = 10;
constexpr int kNoteButtonGap = 16;
constexpr int kButtonH = 26;
constexpr int kClockW = 340;
constexpr int kFineW = 320;

}

int MidiSettingsView::arrange(int width, bool apply) {
    sheet::CardFlow flow(width, apply, &shapes_);
    flow.title(title_);

    flow.open();
    flow.gap(kPortsTop);
    flow.wide(ports_, ports_.preferredHeight());
    flow.rule();
    flow.gap(kNoteGap);
    const int buttonW = btMidi_.isVisible() ? btMidi_.bestWidth() : 0;
    const int noteW = flow.inner() - (buttonW > 0 ? buttonW + kNoteButtonGap : 0);
    const int noteH = wrappedHeight(portsNote_, noteW, sheet::kNoteLineH, sheet::kNoteMoreLineH);
    const auto foot = flow.take(std::max(noteH, buttonW > 0 ? kButtonH : 0));
    if (apply) {
        portsNote_.setBounds(foot.withSize(noteW, noteH));
        if (buttonW > 0)
            btMidi_.setBounds(foot.getRight() - buttonW, foot.getY() - (kButtonH - sheet::kNoteLineH) / 2, buttonW, kButtonH);
    }
    flow.gap(kNoteGap);
    flow.close();

    flow.open();
    flow.labelled(syncLabel_, syncCombo_, kClockW);
    flow.close();

    flow.open();
    flow.wide(oscInput_, sheet::kRowH);
    flow.rule();
    flow.wide(oscOutput_, sheet::kRowH);
    flow.rule();
    flow.wide(oscSerial_, sheet::kRowH);
    flow.close();

    flow.open();
    flow.labelled(padEnable_, padStatus_);
    flow.rule();
    flow.labelled(fineLabel_, fine_, kFineW);
    flow.close();

    if (mappings_.isVisible()) {
        flow.open();
        flow.head(mapHead_);
        flow.note(mapNote_);
        flow.rule();
        flow.wide(mappings_, mappings_.preferredHeight());
        flow.close();
    }
    return flow.end();
}

int MidiSettingsView::preferredHeight(int width) { return arrange(width, false); }

void MidiSettingsView::resized() { arrange(getWidth(), true); }

void MidiSettingsView::paint(juce::Graphics& g) { shapes_.paint(g); }

bool MidiSettingsView::showsAllForTest() const { return sheet::showsAllIn(*this); }

}

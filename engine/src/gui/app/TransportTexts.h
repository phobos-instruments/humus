// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_core/juce_core.h>

#include "gui/app/TransportControl.h"
#include "gui/common/Localisation.h"

namespace hum::transporttexts {

inline juce::String goToEnd() { return tr("main.go-to-end", "Go to end (End)"); }
inline juce::String metronome() { return tr("main-transport.metronome", "Metronome"); }
inline juce::String clickLabel() { return tr("main-transport.click", "Click"); }
inline juce::String loopInMenu() { return tr("main-transport.automation-loop", "Automation Loop"); }
inline juce::String overflow() {
    return tr("main.toolbar-controls-that-do-not-fit", "Toolbar controls that do not fit at this window width");
}

inline juce::String tooltipOf(TransportControl c) {
    switch (c) {
        case TransportControl::GoToStart: return tr("main.go-to-start", "Go to start (Home)");
        case TransportControl::PlayFromStart: return tr("main.play-from-start", "Play From Start");
        case TransportControl::Play: return tr("main.play-space", "Play (Space)");
        case TransportControl::Stop: return tr("main.stop", "Stop");
        case TransportControl::Record: return tr("main.record-the-performance", "Record the performance");
        case TransportControl::Loop: return tr("main.enable-automation-loop", "Enable Automation Loop");
        case TransportControl::Click: return metronome();
        case TransportControl::Undo: return tr("main.undo", "Undo (Ctrl+Z)");
        case TransportControl::Redo: return tr("main.redo", "Redo (Ctrl+Shift+Z)");
        case TransportControl::Panic: return tr("main.panic", "Panic - stop every hanging note");
    }
    return {};
}

inline juce::String menuLabelOf(TransportControl c) {
    if (c == TransportControl::Loop) return loopInMenu();
    if (c == TransportControl::Click) return clickLabel();
    return tooltipOf(c);
}

}

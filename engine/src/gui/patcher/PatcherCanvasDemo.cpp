// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatcherCanvas.h"

namespace hum {

void PatcherCanvas::openAddMenuAt(juce::Point<int> modelPoint) {
    showAddMenu(modelPoint, screenPointOf(modelPoint));
}

void PatcherCanvas::openPickerAt(juce::Point<int> modelPoint) {
    openQuickAdd(modelPoint, screenPointOf(modelPoint));
}

std::optional<juce::Point<int>> PatcherCanvas::portScreenPoint(const std::string& node, int port, bool outlet,
                                                               bool midi, bool video) {
    if (host_.model().byName(node) == nullptr || port < 0) return std::nullopt;
    if (midi) return screenPointOf(outlet ? midiOutletPos(node, port) : midiInletPos(node, port));
    if (video) return screenPointOf(outlet ? videoOutletPos(node, port) : videoInletPos(node, port));
    int ins = 0, outs = 0;
    portCounts(node, ins, outs);
    if (port >= (outlet ? outs : ins)) return std::nullopt;
    return screenPointOf(outlet ? outletPos(node, port, outs) : inletPos(node, port, ins));
}

void PatcherCanvas::showGhostCord(const std::string& node, int outlet, bool midi, bool video,
                                  juce::Point<int> screenEnd) {
    drag_ = Drag::Cord;
    dragNode_ = node;
    cordOutlet_ = outlet;
    cordMidi_ = midi;
    cordVideo_ = video;
    cordControl_ = false;
    cordEnd_ = modelPos(getLocalPoint(nullptr, screenEnd));
    repaint();
}

void PatcherCanvas::hideGhostCord() {
    if (drag_ != Drag::Cord) return;
    drag_ = Drag::None;
    repaint();
}

}

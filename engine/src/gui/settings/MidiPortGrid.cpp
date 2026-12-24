// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/settings/MidiPortGrid.h"

#include <cstddef>

#include "gui/app/AppSettings.h"
#include "gui/common/Localisation.h"
#include "gui/sheet/SheetCard.h"

namespace hum {

namespace {

constexpr int kNoneId = 1;
constexpr int kMissingId = 2;
constexpr int kFirstDeviceId = 100;

juce::String keyOf(bool input, int port) {
    return juce::String(input ? "midi.in." : "midi.out.") + juce::String(port + 1);
}

}

MidiPortGrid::MidiPortGrid()
    : fold_(tr("midi-settings.later-ports", "Ports {from} to {to}",
               {{"from", juce::String(kAlwaysShown + 1)}, {"to", juce::String(MidiState::kPorts)}})) {
    inputsLabel_.setText(tr("midi-settings.midi-inputs", "MIDI Inputs"), juce::dontSendNotification);
    outputsLabel_.setText(tr("midi-settings.midi-outputs", "MIDI Outputs"), juce::dontSendNotification);
    for (auto* l : {&inputsLabel_, &outputsLabel_}) {
        sheet::styleHead(*l);
        addAndMakeVisible(*l);
    }
    for (int p = 0; p < MidiState::kPorts; ++p) {
        setUp(inRows_[(size_t) p], true, p);
        setUp(outRows_[(size_t) p], false, p);
    }
    fold_.onClick = [this] { showFold(!fold_.open()); };
    addAndMakeVisible(fold_);
    rebuild();
    showFold(laterInUse() > 0);
    listConn_ = juce::MidiDeviceListConnection::make([this] { rebuild(); });
}

void MidiPortGrid::setUp(PortRow& row, bool input, int port) {
    row.label.setText((input ? tr("midi-settings.midiin", "MidiIn") : tr("midi-settings.midiout", "MidiOut"))
                          + juce::String(port + 1),
                      juce::dontSendNotification);
    sheet::styleNote(row.label);
    addAndMakeVisible(row.label);
    row.combo.onChange = [this, &row, input, port] { choose(row, input, port); };
    addAndMakeVisible(row.combo);
}

void MidiPortGrid::rebuild() {
    inputs_.clear();
    for (const auto& dev : juce::MidiInput::getAvailableDevices()) inputs_.push_back(dev);
    outputs_.clear();
    for (const auto& dev : juce::MidiOutput::getAvailableDevices()) outputs_.push_back(dev);
    for (int p = 0; p < MidiState::kPorts; ++p) {
        fill(inRows_[(size_t) p], true, p);
        fill(outRows_[(size_t) p], false, p);
    }
    showFold(fold_.open() || laterInUse() > 0);
}

void MidiPortGrid::fill(PortRow& row, bool input, int port) {
    const auto& devs = input ? inputs_ : outputs_;
    const auto key = keyOf(input, port);
    const auto want = AppSettings::instance().getString(key);
    row.combo.clear(juce::dontSendNotification);
    row.combo.addItem(tr("midi-settings.none", "(none)"), kNoneId);
    int selected = kNoneId;
    for (int i = 0; i < (int) devs.size(); ++i) {
        row.combo.addItem(devs[(size_t) i].name, kFirstDeviceId + i);
        if (devs[(size_t) i].identifier == want) selected = kFirstDeviceId + i;
    }
    if (want.isNotEmpty() && selected == kNoneId) {
        const auto saved = AppSettings::instance().getString(key + ".name");
        row.combo.addItem(saved.isNotEmpty()
                              ? tr("midi-settings.device-not-connected", "{name} (not connected)", {{"name", saved}})
                              : tr("midi-settings.not-connected", "(not connected)"),
                          kMissingId);
        selected = kMissingId;
    }
    row.combo.setSelectedId(selected, juce::dontSendNotification);
}

void MidiPortGrid::choose(PortRow& row, bool input, int port) {
    const int id = row.combo.getSelectedId();
    if (id == kMissingId) return;
    juce::String ident, name;
    const auto& devs = input ? inputs_ : outputs_;
    if (id >= kFirstDeviceId && id - kFirstDeviceId < (int) devs.size()) {
        ident = devs[(size_t) (id - kFirstDeviceId)].identifier;
        name = devs[(size_t) (id - kFirstDeviceId)].name;
    }
    const auto key = keyOf(input, port);
    AppSettings::instance().set(key, ident);
    AppSettings::instance().set(key + ".name", name);
    showFold(fold_.open());
    if (onChosen) onChosen();
}

int MidiPortGrid::laterInUse() const {
    int used = 0;
    for (int p = kAlwaysShown; p < MidiState::kPorts; ++p)
        for (const bool input : {true, false})
            if (AppSettings::instance().getString(keyOf(input, p)).isNotEmpty()) ++used;
    return used;
}

void MidiPortGrid::showFold(bool open) {
    const int used = laterInUse();
    const bool wasOpen = fold_.open();
    fold_.show(open, used == 0 ? tr("midi-settings.none-in-use", "None in use")
                               : trn("midi-settings.ports-in-use", "{n} in use", "{n} in use", used),
               false);
    for (int p = kAlwaysShown; p < MidiState::kPorts; ++p)
        for (auto* row : {&inRows_[(size_t) p], &outRows_[(size_t) p]}) {
            row->label.setVisible(open);
            row->combo.setVisible(open);
        }
    resized();
    if (open != wasOpen && onHeight) onHeight();
}

int MidiPortGrid::preferredHeight() const {
    const int rows = fold_.open() ? MidiState::kPorts : kAlwaysShown;
    return kHeadH + rows * kRowH + kFoldH;
}

void MidiPortGrid::resized() {
    auto r = getLocalBounds();
    const int column = (r.getWidth() - kColumnGap) / 2;
    auto head = r.removeFromTop(kHeadH);
    inputsLabel_.setBounds(head.removeFromLeft(column));
    head.removeFromLeft(kColumnGap);
    outputsLabel_.setBounds(head);
    const auto place = [column](PortRow& in, PortRow& out, juce::Rectangle<int> line) {
        line = line.withSizeKeepingCentre(line.getWidth(), sheet::kControlH);
        auto left = line.removeFromLeft(column);
        line.removeFromLeft(kColumnGap);
        in.label.setBounds(left.removeFromLeft(kPortLabelW));
        in.combo.setBounds(left);
        out.label.setBounds(line.removeFromLeft(kPortLabelW));
        out.combo.setBounds(line);
    };
    for (int p = 0; p < kAlwaysShown; ++p) place(inRows_[(size_t) p], outRows_[(size_t) p], r.removeFromTop(kRowH));
    fold_.setBounds(r.removeFromTop(kFoldH));
    for (int p = kAlwaysShown; p < MidiState::kPorts; ++p)
        place(inRows_[(size_t) p], outRows_[(size_t) p], fold_.open() ? r.removeFromTop(kRowH) : juce::Rectangle<int>());
}

}

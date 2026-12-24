// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/host/SettingsHost.h"
#include "gui/settings/MidiMappingList.h"
#include "gui/settings/MidiPortGrid.h"
#include "gui/settings/OscNetRows.h"
#include "gui/settings/OscSerialRow.h"
#include "gui/sheet/CardFlow.h"
#include "gui/sheet/SheetButton.h"
#include "gui/sheet/TallPage.h"

namespace hum {

class MidiSettingsView : public TallPage, private juce::Timer {
public:
    explicit MidiSettingsView(SettingsHost* host);

    int preferredHeight(int width) override;
    void paint(juce::Graphics& g) override;
    void resized() override;

    bool showsAllForTest() const;
    int cardsForTest() const { return (int) shapes_.cards.size(); }
    MidiPortGrid& portsForTest() { return ports_; }
    MidiMappingList& mappingsForTest() { return mappings_; }
    juce::String clockForTest() const { return syncCombo_.getText(); }

private:
    void timerCallback() override;
    void applyToHost();
    void setUpClock();
    void setUpControllers();
    int arrange(int width, bool apply);

    SettingsHost* host_;
    juce::Label title_, portsNote_, syncLabel_, padStatus_, fineLabel_, mapHead_, mapNote_;
    MidiPortGrid ports_;
    SheetButton btMidi_;
    juce::ComboBox syncCombo_;
    OscInputRow oscInput_;
    OscOutputRow oscOutput_;
    OscSerialRow oscSerial_;
    SheetTick padEnable_;
    juce::Slider fine_;
    MidiMappingList mappings_;
    sheet::CardShapes shapes_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiSettingsView)
};

}

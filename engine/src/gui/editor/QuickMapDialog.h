// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/midi/MidiControl.h"
#include "core/midi/MidiHold.h"
#include "core/midi/MidiSource.h"
#include "core/params/RangeEnd.h"
#include "gui/common/Localisation.h"
#include "gui/editor/ParamLearners.h"
#include "gui/properties/ModeChips.h"
#include "gui/host/BrickHost.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

class QuickMapDialog : public juce::Component, private juce::Timer {
public:
    static void show(BrickHost& host, const std::string& organism, const std::string& param);
    static void close();
    static void revertOpen();
    static bool isOpen();

    QuickMapDialog(BrickHost& host, std::string organism, std::string param);
    ~QuickMapDialog() override;

    void resized() override;
    void paint(juce::Graphics& g) override { g.fillAll(Palette::panel); }

    int slotCountForTest() const { return (int) slots_.size(); }
    std::string slotNameForTest(int slot) const;
    void setModeForTest(RangeMode want);
    std::string slotSourceForTest(int slot) const;
    void learnSlotForTest(int slot);
    std::string slotBehaviourForTest(int slot) const;
    void pickTypeForTest(int slot, ControlType t);
    void okForTest() { commit(); }
    void cancelForTest() { revert(); }

private:
    struct Slot {
        RangeEnd end = RangeEnd::Whole;
        std::string param;
        juce::Label head, sourceLabel, deviceLabel, numberLabel;
        juce::TextButton learn{tr("quick-map.learn", "Learn")};
        juce::ComboBox device;
        juce::TextEditor number;
        juce::TextButton clear{tr("quick-map.clear", "Clear")};
        juce::Label howLabel;
        ModeChips<ControlType> type;
        juce::ComboBox how;
    };

    void buildSlot(Slot& s, RangeEnd end);
    void buildSlots();
    RangeMode mode() const;
    static RangeMode modeOfId(int id);
    static int idOfMode(RangeMode m);
    const MidiMapEntry* entryFor(const std::string& param) const;
    void refresh();
    void armSlot(Slot& s);
    void applySlot(Slot& s);
    void showBehaviour(Slot& s, const ControlShape& shape);
    void pickType(Slot& s, ControlType t);
    void pickHow(Slot& s);
    void fitToSlots();
    void commit();
    void revert();
    void restoreMap();
    void timerCallback() override;
    std::pair<double, double> bounds() const;

    BrickHost& host_;
    std::string organism_, param_;
    juce::Label paramLine_, rangeLine_, modeLabel_;
    juce::ComboBox mode_;
    bool ranged_ = false;
    std::vector<std::unique_ptr<Slot>> slots_;
    std::vector<MidiMapEntry> before_;
    std::shared_ptr<const MidiHold> hold_;
    std::vector<std::string> devices_;
    juce::TextButton okBtn_{tr("quick-map.ok", "OK")}, cancelBtn_{tr("quick-map.cancel", "Cancel")};
    bool wasArmed_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(QuickMapDialog)
};

}

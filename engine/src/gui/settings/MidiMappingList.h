// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/midi/MidiControl.h"
#include "gui/host/SettingsHost.h"
#include "gui/sheet/SheetButton.h"

namespace hum {

class MidiMappingList : public juce::Component {
public:
    static constexpr int kRowH = 34;

    std::function<void()> onHeight;

    explicit MidiMappingList(SettingsHost* host);

    void refreshIfChanged();
    void rebuild();
    int preferredHeight() const;
    void paint(juce::Graphics& g) override;
    void resized() override;

    int rowsForTest() const { return (int) rows_.size(); }
    juce::String rowTextForTest(int row) const { return rows_[(size_t) row].text->getText(); }
    bool removableForTest(int row) const { return rows_[(size_t) row].remove != nullptr; }

private:
    struct Row {
        std::unique_ptr<juce::Label> text;
        std::unique_ptr<SheetButton> remove;
        std::unique_ptr<SheetTick> latching, ownAction;
    };

    std::size_t mappingCount() const;
    void addRow(const juce::String& text, std::function<void()> remove);
    void addModifierRow(const MidiModifier& m);
    void addEmptyRow();

    SettingsHost* host_;
    std::vector<Row> rows_;
    std::size_t lastCount_ = ~(std::size_t) 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiMappingList)
};

}

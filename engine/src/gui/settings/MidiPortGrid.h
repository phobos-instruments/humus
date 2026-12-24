// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <functional>
#include <vector>

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/host/MidiState.h"
#include "gui/sheet/FoldHeader.h"

namespace hum {

class MidiPortGrid : public juce::Component {
public:
    static constexpr int kHeadH = 26;
    static constexpr int kRowH = 34;
    static constexpr int kFoldH = 36;
    static constexpr int kAlwaysShown = 4;
    static constexpr int kColumnGap = 24;
    static constexpr int kPortLabelW = 62;

    std::function<void()> onChosen;
    std::function<void()> onHeight;

    MidiPortGrid();

    void rebuild();
    int preferredHeight() const;
    void resized() override;

    bool foldOpenForTest() const { return fold_.open(); }
    juce::String foldWordsForTest() const { return fold_.wordsForTest(); }
    bool portShownForTest(int port) const { return inRows_[(size_t) port].combo.isVisible(); }
    void clickFoldForTest() {
        if (fold_.onClick) fold_.onClick();
    }

private:
    struct PortRow {
        juce::Label label;
        juce::ComboBox combo;
    };

    void setUp(PortRow& row, bool input, int port);
    void fill(PortRow& row, bool input, int port);
    void choose(PortRow& row, bool input, int port);
    int laterInUse() const;
    void showFold(bool open);

    juce::Label inputsLabel_, outputsLabel_;
    std::array<PortRow, MidiState::kPorts> inRows_, outRows_;
    std::vector<juce::MidiDeviceInfo> inputs_, outputs_;
    FoldHeader fold_;
    juce::MidiDeviceListConnection listConn_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiPortGrid)
};

}

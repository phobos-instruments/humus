// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum {

class SegmentedChoice : public juce::Component {
public:
    static constexpr int kMost = 3;

    explicit SegmentedChoice(const juce::StringArray& titles);
    ~SegmentedChoice() override;

    static bool suits(const juce::StringArray& titles, int width);

    std::function<void(int index)> onPick;

    void setChosen(int index);
    int chosen() const;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    class Segment;

    std::vector<std::unique_ptr<Segment>> segments_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SegmentedChoice)
};

}

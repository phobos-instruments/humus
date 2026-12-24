// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/assistant/MakerPicker.h"

namespace hum {

class AssistantHost;

namespace samplelab {

struct Aim {
    std::string organism;
    std::string param;
};

using Present = std::function<void(std::unique_ptr<juce::Component> card)>;

}

class SampleLabPanel : public juce::Component {
public:
    SampleLabPanel(AssistantHost& host, samplelab::Present present, std::function<void()> onChanged, samplelab::Aim aim = {});

    std::function<void()> onClose;
    std::function<void()> onOpenIntegrations;

    void resized() override;

    MakerPicker& madeByForTest() { return madeBy_; }
    juce::String generateForTest() const { return generate_.getButtonText(); }
    bool canGenerateForTest() const { return generate_.isEnabled(); }
    juce::String ontoForTest() const { return onto_.getText(); }
    juce::String countForTest() const { return count_.getText(); }
    bool countFixedForTest() const { return !count_.isEnabled(); }
    void typeForTest(const juce::String& words) { prompt_.setText(words, false); }
    void generateNowForTest() { generate(); }

private:
    void showMaker();
    void generate();
    void fillOnto();
    void fillCount();
    bool aimed() const { return !aim_.organism.empty(); }

    AssistantHost& host_;
    samplelab::Present present_;
    std::function<void()> onChanged_;
    samplelab::Aim aim_;
    juce::StringArray samplers_;

    juce::Label intro_, describe_, countLabel_, ontoLabel_;
    juce::TextEditor prompt_;
    MakerPicker madeBy_;
    juce::TextButton generate_, cancel_;
    juce::ComboBox count_, onto_;
};

}

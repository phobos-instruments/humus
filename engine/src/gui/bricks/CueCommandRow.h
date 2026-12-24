// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/editor/lists/CueCommandsModel.h"

namespace hum {

class CueCommandsView;

class CueCommandRow : public juce::Component {
public:
    static constexpr int kKind = 80, kBox = 86, kControl = 96, kPair = 4, kGap = 6, kToWord = 18, kTo = 46,
                         kOverWord = 30, kOver = 36, kSeconds = 12, kCurve = 74, kRemove = 22, kRun = 22, kField = 24;

    CueCommandRow(CueCommandsView& owner, int index);

    void sync(const cues::Command& command, lists::CommandKind kind, CueMotion motion, bool missing);
    void resized() override;
    void paint(juce::Graphics& g) override;

    lists::CommandKind kind() const { return kind_; }
    juce::TextEditor& toField() { return to_; }
    juce::TextEditor& overField() { return over_; }
    juce::ComboBox& boxField() { return box_; }
    juce::ComboBox& controlField() { return control_; }
    void fillBoxes();
    void fillControls();
    void showLit(bool lit);
    bool litShown() const { return run_.lit; }
    juce::Button& runButton() { return run_; }

private:
    class FreshBox : public juce::ComboBox {
    public:
        std::function<void()> refill;
        void showPopup() override {
            if (refill) refill();
            juce::ComboBox::showPopup();
        }
    };

    class RunLamp : public juce::Button {
    public:
        RunLamp() : juce::Button("run") {}
        bool lit = false;
        juce::Colour tint;
        void paintButton(juce::Graphics& g, bool over, bool down) override;
    };

    void typed(juce::TextEditor& field, bool& typing, std::function<void(double, bool)> commit);
    void picked(int id);
    void showTarget();
    void syncChoices();

    CueCommandsView& owner_;
    const int index_;
    cues::Command command_;
    lists::CommandKind kind_ = lists::CommandKind::Set;
    CueMotion motion_ = CueMotion::Jump;
    bool missing_ = false, unset_ = true, timed_ = false;
    bool typingTo_ = false, typingOver_ = false;
    juce::ComboBox kindBox_, curve_, choice_;
    FreshBox box_, control_;
    juce::TextEditor to_, over_;
    RunLamp run_;
    juce::TextButton remove_;
    std::vector<std::string> boxNames_, controlNames_;
    std::vector<double> choiceValues_;
    std::string choicesFor_;
    juce::Rectangle<int> toWord_, overWord_, secondsWord_, values_, tail_;
};

}

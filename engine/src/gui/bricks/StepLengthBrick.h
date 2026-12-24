// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cmath>
#include <functional>
#include <string>
#include <utility>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/common/Localisation.h"
#include "gui/editor/AutomateMenu.h"
#include "gui/editor/Mappable.h"
#include "gui/editor/OrganismEditor.h"
#include "gui/editor/ParamRanges.h"
#include "gui/editor/SetValuePopup.h"
#include "gui/editor/grids/StepShape.h"
#include "gui/host/BrickHost.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"
#include "hum/PatternMatrix.h"
#include "io/PatchDocument.h"

namespace hum {

class StepLengthBrick : public OrganismEditor {
public:
    StepLengthBrick(BrickHost& host, std::string name) : host_(host), name_(std::move(name)) {
        stepsLabel_.setText(tr("step-length.steps", "Steps"), juce::dontSendNotification);
        rateLabel_.setText(tr("step-length.rate", "Rate"), juce::dontSendNotification);
        for (auto* l : {&stepsLabel_, &rateLabel_}) {
            l->setFont(juce::FontOptions(12.0f));
            l->setColour(juce::Label::textColourId, Palette::textDim);
            l->setJustificationType(juce::Justification::centredRight);
        }
        fewer_.setButtonText(juce::String::fromUTF8("\xe2\x97\x80"));
        more_.setButtonText(juce::String::fromUTF8("\xe2\x96\xb6"));
        fewer_.setTooltip(tr("step-length.fewer", "One step fewer"));
        more_.setTooltip(tr("step-length.more", "One step more"));
        fewer_.onClick = [this] { step(-1); };
        more_.onClick = [this] { step(1); };
        fewer_.onRightClick = [this](juce::Point<int> at) { mapStep(-1, at); };
        more_.onRightClick = [this](juce::Point<int> at) { mapStep(1, at); };
        count_.setJustificationType(juce::Justification::centred);
        count_.setFont(juce::FontOptions(12.0f));
        count_.setTooltip(tr("step-length.count",
                             "How many steps play before the pattern loops, 1 to 32; double-click to type a number"));
        count_.onDoubleClick = [this] { typeCount(); };
        for (int i = 0; i < grids::stepshape::rateCount(); ++i)
            rate_.addItem(grids::stepshape::rateLabel(i), i + 1);
        rate_.setTooltip(tr("step-length.rate-tip", "How long each step lasts; T is a triplet, three in the time of two"));
        rate_.onChange = [this] {
            if (grids::stepshape::setRate(host_, name_, rate_.getSelectedId() - 1)) changed();
        };
        for (auto* c : std::initializer_list<juce::Component*> {&stepsLabel_, &fewer_, &count_, &more_, &rateLabel_, &rate_})
            addAndMakeVisible(c);
        show();
    }

    std::function<void()> onChanged;

    int steps() const { return grids::stepshape::stepCount(host_, name_); }
    juce::ComboBox& rateBox() { return rate_; }
    juce::Button& moreButton() { return more_; }
    juce::Button& fewerButton() { return fewer_; }
    juce::Label& countLabel() { return count_; }
    bool moreMarkedForTest() const { return more_.markedForTest(); }

    void step(int by) {
        if (grids::stepshape::setStepCount(host_, name_, steps() + by)) changed();
    }

    void typeCount() {
        if (steps() == 0) return;
        SetValuePopup::show(count_.getScreenBounds(), tr("step-length.steps", "Steps"), steps(), 1.0, kMaxPatternSteps,
                            1.0, Unit::None, false,
                            [safe = juce::Component::SafePointer<StepLengthBrick>(this)](double typed) {
                                if (safe != nullptr) safe->take(typed);
                            });
    }

    void reloadValues() override { show(); }
    void refreshAutomatedValues() override {
        if (show() && onChanged) onChanged();
    }
    int preferredContentWidth() const override { return 292; }
    int preferredContentHeight(int) const override { return 22; }

    void resized() override {
        auto r = getLocalBounds();
        auto left = r.removeFromLeft(r.getWidth() / 2);
        stepsLabel_.setBounds(left.removeFromLeft(44));
        left.removeFromLeft(4);
        const int arrow = juce::jmin(28, left.getWidth() / 3);
        fewer_.setBounds(left.removeFromLeft(arrow).reduced(1, 0));
        more_.setBounds(left.removeFromRight(arrow).reduced(1, 0));
        count_.setBounds(left);
        r.removeFromLeft(8);
        rateLabel_.setBounds(r.removeFromLeft(40));
        r.removeFromLeft(4);
        rate_.setBounds(r);
    }

private:
    void changed() { refreshAutomatedValues(); }

    void take(double typed) {
        if (grids::stepshape::setStepCount(host_, name_, (int) std::lround(typed))) changed();
    }

    bool show() {
        const int n = steps();
        const int id = grids::stepshape::rateChoice(host_, name_) + 1;
        const bool moved = shownSteps_ >= 0 && (n != shownSteps_ || id != shownRate_);
        shownSteps_ = n;
        shownRate_ = id;
        const juce::String text(n);
        if (count_.getText() != text) count_.setText(text, juce::dontSendNotification);
        fewer_.setEnabled(n > 1);
        more_.setEnabled(n > 0 && n < kMaxPatternSteps);
        if (rate_.getSelectedId() != id) rate_.setSelectedId(id, juce::dontSendNotification);
        fewer_.setMarks(paramIsControlled(host_, name_, stepAction(grids::stepshape::kCountTarget, -1)), false);
        more_.setMarks(paramIsControlled(host_, name_, stepAction(grids::stepshape::kCountTarget, 1)), false);
        fewer_.setLearning(host_.isLearnTarget(name_, stepAction(grids::stepshape::kCountTarget, -1)));
        more_.setLearning(host_.isLearnTarget(name_, stepAction(grids::stepshape::kCountTarget, 1)));
        return moved;
    }

    void mapStep(int direction, juce::Point<int> at) {
        showAutomateMenu(host_, name_, stepAction(grids::stepshape::kCountTarget, direction), at,
                         [safe = juce::Component::SafePointer<StepLengthBrick>(this)] {
                             if (safe != nullptr) safe->show();
                         },
                         false);
    }

    BrickHost& host_;
    std::string name_;
    struct CountLabel : juce::Label {
        std::function<void()> onDoubleClick;
        void mouseDoubleClick(const juce::MouseEvent&) override {
            if (onDoubleClick) onDoubleClick();
        }
    };

    juce::Label stepsLabel_, rateLabel_;
    CountLabel count_;
    Mappable<juce::TextButton> fewer_, more_;
    juce::ComboBox rate_;
    int shownSteps_ = -1, shownRate_ = -1;
};

}

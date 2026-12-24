// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <utility>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/integrations/Recipe.h"
#include "gui/common/Localisation.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

class LinePrompt : public juce::Component {
public:
    static constexpr int kWidth = 420;
    static constexpr int kHeight = 88;
    static constexpr int kButtonW = 72;

    struct Kind {
        juce::String title;
        juce::String placeholder;
        juce::String button;
        std::function<bool(const std::string&)> accept;
        bool pasteLinks = false;
    };

    static Kind link(const juce::String& title) {
        return {title, "https://", tr("link-prompt.get", "Get"), [](const std::string& s) { return linkAcceptable(s); }, true};
    }

    static Kind words(const juce::String& title, const juce::String& placeholder) {
        return {title, placeholder, tr("line-prompt.make", "Make"), [](const std::string& s) { return !s.empty(); }, false};
    }

    static void show(juce::Rectangle<int> anchor, Kind kind, std::function<void(std::string)> onLine) {
        auto owned = std::make_unique<LinePrompt>(std::move(kind), std::move(onLine));
        auto* raw = owned.get();
        auto& box = juce::CallOutBox::launchAsynchronously(std::move(owned), anchor, nullptr);
        raw->box_ = &box;
    }

    LinePrompt(Kind kind, std::function<void(std::string)> onLine) : kind_(std::move(kind)), onLine_(std::move(onLine)) {
        title_.setText(kind_.title, juce::dontSendNotification);
        title_.setColour(juce::Label::textColourId, Palette::textDim);
        addAndMakeVisible(title_);
        const auto pasted = juce::SystemClipboard::getTextFromClipboard().trim();
        if (kind_.pasteLinks && linkAcceptable(pasted.toStdString())) field_.setText(pasted, juce::dontSendNotification);
        field_.setTextToShowWhenEmpty(kind_.placeholder, Palette::textDim);
        field_.onReturnKey = [this] { commit(); };
        field_.onTextChange = [this] { okBtn_.setEnabled(acceptable()); };
        addAndMakeVisible(field_);
        okBtn_.setButtonText(kind_.button);
        okBtn_.onClick = [this] { commit(); };
        okBtn_.setEnabled(acceptable());
        addAndMakeVisible(okBtn_);
        setSize(kWidth, kHeight);
    }

    void visibilityChanged() override {
        if (isShowing()) {
            field_.grabKeyboardFocus();
            field_.selectAll();
        }
    }

    void resized() override {
        auto r = getLocalBounds().reduced(8);
        title_.setBounds(r.removeFromTop(18));
        r.removeFromTop(4);
        field_.setBounds(r.removeFromTop(24));
        r.removeFromTop(8);
        okBtn_.setBounds(r.removeFromTop(24).removeFromRight(kButtonW));
    }

private:
    bool acceptable() const { return kind_.accept && kind_.accept(field_.getText().trim().toStdString()); }

    void commit() {
        if (!acceptable()) return;
        const auto line = field_.getText().trim().toStdString();
        auto cb = onLine_;
        if (box_ != nullptr) box_->dismiss();
        if (cb) cb(line);
    }

    juce::Label title_;
    juce::TextEditor field_;
    Kind kind_;
    juce::TextButton okBtn_;
    std::function<void(std::string)> onLine_;
    juce::CallOutBox* box_ = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LinePrompt)
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/app/TimedCard.h"
#include "gui/common/Localisation.h"
#include "gui/sheet/SheetButton.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

class PromptEditor : public juce::TextEditor {
public:
    std::function<void()> onSend;

    bool keyPressed(const juce::KeyPress& k) override {
        if (k.getKeyCode() != juce::KeyPress::returnKey) return juce::TextEditor::keyPressed(k);
        if (k.getModifiers().isShiftDown()) insertTextAtCaret("\n");
        else if (onSend) onSend();
        return true;
    }
};

class ChatInput : public juce::Component, private juce::Timer {
public:
    static constexpr int kMostLines = 4;
    static constexpr float kFont = 13.5f;
    static constexpr int kLineH = 18;
    static constexpr int kPadX = 10;
    static constexpr int kPadY = 7;
    static constexpr int kButtonW = 64;
    static constexpr int kButtonH = 30;
    static constexpr int kGap = 8;
    static constexpr int kBarH = 3;
    static constexpr int kBarRoom = 7;
    static constexpr float kCorner = 8.0f;

    std::function<void()> onSend, onStop, onHeight;

    ChatInput() : button_(tr("assistant-pane.send", "Send"), SheetButton::Weight::Lead) {
        field_.setMultiLine(true, true);
        field_.setReturnKeyStartsNewLine(false);
        field_.setScrollbarsShown(true);
        field_.setFont(juce::FontOptions(kFont));
        field_.setIndents(0, 0);
        field_.setBorder({});
        for (const auto id : {juce::TextEditor::backgroundColourId, juce::TextEditor::outlineColourId,
                              juce::TextEditor::focusedOutlineColourId, juce::TextEditor::shadowColourId})
            field_.setColour(id, juce::Colours::transparentBlack);
        field_.setColour(juce::TextEditor::textColourId, Palette::text);
        field_.onSend = [this] { if (!working_ && onSend) onSend(); };
        field_.onTextChange = [this] { heightMayHaveChanged(); };
        idleWords();
        addAndMakeVisible(field_);
        button_.onClick = [this] {
            if (working_) { if (onStop) onStop(); }
            else if (onSend) onSend();
        };
        addAndMakeVisible(button_);
    }

    juce::TextEditor& editor() { return field_; }
    SheetButton& button() { return button_; }
    bool working() const { return working_; }
    int seconds() const { return ticks_ / TimedCard::kTickHz; }

    void fill(const juce::String& text) {
        field_.setText(text, true);
        field_.moveCaretToEnd();
        field_.grabKeyboardFocus();
    }

    void setWorking(bool on) {
        if (on == working_) return;
        working_ = on;
        ticks_ = 0;
        field_.setEnabled(!on);
        button_.setButtonText(on ? tr("assistant-pane.stop", "Stop") : tr("assistant-pane.send", "Send"));
        if (on) { workingWords(); startTimerHz(TimedCard::kTickHz); }
        else { stopTimer(); idleWords(); }
        repaint();
    }

    int lines() const {
        const int tall = field_.getTextHeight();
        return std::clamp((int) std::ceil((float) tall / (float) kLineH), 1, kMostLines);
    }

    int preferredHeight() const { return std::max(kButtonH, lines() * kLineH + 2 * kPadY) + kBarRoom; }

    void resized() override {
        auto r = getLocalBounds();
        r.removeFromBottom(kBarRoom);
        button_.setBounds(r.removeFromRight(kButtonW).removeFromBottom(kButtonH));
        r.removeFromRight(kGap);
        frame_ = r;
        field_.setBounds(r.reduced(kPadX, kPadY));
    }

    void paint(juce::Graphics& g) override {
        const auto box = frame_.toFloat().reduced(0.5f);
        g.setColour(Palette::panelLight);
        g.fillRoundedRectangle(box, kCorner);
        g.setColour(field_.hasKeyboardFocus(true) ? Palette::accent.withAlpha(alpha::muted) : Palette::border);
        g.drawRoundedRectangle(box, kCorner, 1.0f);
        if (working_)
            TimedCard::paintWorkingBar(g, {(float) frame_.getX() + kCorner, (float) frame_.getBottom() + 3.0f,
                                           (float) frame_.getWidth() - 2.0f * kCorner, (float) kBarH}, ticks_);
    }

    void focusOfChildComponentChanged(FocusChangeType) override { repaint(); }

private:
    void timerCallback() override {
        const int before = seconds();
        ++ticks_;
        if (seconds() != before) workingWords();
        repaint(0, frame_.getBottom(), getWidth(), kBarRoom);
    }

    void idleWords() {
        field_.setTextToShowWhenEmpty(tr("assistant-pane.ask-lines", "Ask for a patch, a chain, a tweak..."), Palette::textDim);
    }

    void workingWords() {
        field_.setTextToShowWhenEmpty(tr("assistant-pane.working-for", "Working... {seconds} s", {{"seconds", juce::String(seconds())}}),
                                      Palette::textDim);
        field_.repaint();
    }

    void heightMayHaveChanged() {
        if (const int now = lines(); now != shownLines_) {
            shownLines_ = now;
            if (onHeight) onHeight();
        }
    }

    PromptEditor field_;
    SheetButton button_;
    juce::Rectangle<int> frame_;
    bool working_ = false;
    int ticks_ = 0;
    int shownLines_ = 1;
};

}

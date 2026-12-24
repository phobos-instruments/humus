// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <memory>
#include <utility>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/assistant/AssistantCard.h"
#include "gui/assistant/AssistantEngine.h"
#include "gui/assistant/AssistantTranscript.h"
#include "gui/assistant/ChatInput.h"
#include "gui/assistant/ChatSuggestions.h"
#include "gui/assistant/MakerPicker.h"
#include "gui/host/AssistantHost.h"
#include "gui/app/FreeWindow.h"
#include "gui/app/TimedCard.h"
#include "gui/style/LookAndFeel.h"
#include "gui/common/Localisation.h"

namespace hum {

class AssistantPane : public juce::Component {
public:
    static constexpr int kPad = 10;
    static constexpr int kHeaderPad = 6;

    AssistantPane(AssistantHost& host, std::function<void()> onPatchEdited)
        : host_(host), engine_(host),
          answeredBy_(host, integrations::Service::TextToText, tr("assistant-pane.answered-by", "Answered by:"), kAnsweredByW) {
        answeredBy_.useHeaderLook();
        answeredBy_.onChanged = [this] { resized(); };
        addAndMakeVisible(answeredBy_);
        viewport_.setViewedComponent(&transcript_, false);
        viewport_.setScrollBarsShown(true, false);
        addAndMakeVisible(viewport_);

        suggestions_.onPick = [this](const juce::String& text) { input_.fill(text); };
        addAndMakeVisible(suggestions_);
        input_.onSend = [this] { sendNow(); };
        input_.onStop = [this] { engine_.stop(); };
        input_.onHeight = [this] { resized(); };
        addAndMakeVisible(input_);

        engine_.onLine = [this](const juce::String& role, const juce::String& text) {
            if (role == "assistant") lastReply_ = text;
            transcript_.say(role, text);
            transcript_.layoutTo(viewport_.getMaximumVisibleWidth());
            viewport_.setViewPositionProportionately(0.0, 1.0);
            if (suggestions_.isVisible() && transcript_.asked()) resized();
        };
        engine_.onBusy = [this](bool b) {
            input_.setWorking(b);
            transcript_.setWorking(b);
            if (!b) input_.editor().grabKeyboardFocus();
        };
        engine_.onPatchEdited = std::move(onPatchEdited);

        transcript_.say("assistant",
                        tr("assistant-pane.greeting",
                           "I can build and edit this patch. Try **make a tremolo delay on the "
                           "master**, or ask **why is this silent?**"));
        setSize(480, 600);
    }

    void resized() override {
        auto r = getLocalBounds();
        auto head = r.removeFromTop(answeredBy_.preferredHeight() + 2 * kHeaderPad);
        divider_ = head.getBottom();
        answeredBy_.setBounds(head.reduced(kPad, kHeaderPad));
        auto foot = r.removeFromBottom(input_.preferredHeight() + kPad).reduced(kPad, 0);
        input_.setBounds(foot.removeFromTop(input_.preferredHeight()));
        suggestions_.setVisible(!transcript_.asked());
        if (suggestions_.isVisible()) {
            const int tall = suggestions_.preferredHeight(r.getWidth() - 2 * kPad);
            suggestions_.setBounds(r.removeFromBottom(tall + kPad).reduced(kPad, 0).withHeight(tall));
        }
        viewport_.setBounds(r);
        transcript_.layoutTo(viewport_.getMaximumVisibleWidth());
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(Palette::background);
        g.setColour(Palette::panel);
        g.fillRect(0, 0, getWidth(), divider_);
        g.setColour(Palette::border);
        g.drawHorizontalLine(divider_, 0.0f, (float) getWidth());
    }

    bool busy() const { return engine_.busy(); }
    void stopNow() { engine_.stop(); }
    const juce::String& lastAsk() const { return lastAsk_; }
    const juce::String& lastReply() const { return lastReply_; }
    AssistantHost& host() { return host_; }
    MakerPicker& answeredBy() { return answeredBy_; }
    void sendForTest() { sendNow(); }
    AssistantTranscript& transcriptForTest() { return transcript_; }
    juce::TextEditor& inputForTest() { return input_.editor(); }
    ChatInput& chatForTest() { return input_; }
    ChatSuggestions& suggestionsForTest() { return suggestions_; }
    juce::Rectangle<int> viewportBoundsForTest() const { return viewport_.getBounds(); }

private:
    static constexpr int kAnsweredByW = 90;

    void sendNow() {
        const auto text = input_.editor().getText().trim();
        if (text.isEmpty() || engine_.busy()) return;
        if (answeredBy_.standing() == MakerPicker::Standing::Blocked) {
            engine_.onLine("error", answeredBy_.stateText());
            return;
        }
        input_.editor().clear();
        lastAsk_ = text;
        engine_.send(text);
    }

    AssistantHost& host_;
    AssistantEngine engine_;
    MakerPicker answeredBy_;
    AssistantTranscript transcript_;
    juce::Viewport viewport_;
    ChatSuggestions suggestions_;
    ChatInput input_;
    juce::String lastAsk_, lastReply_;
    int divider_ = 0;
};

inline std::unique_ptr<AssistantCard> assistantCardFor(AssistantPane& pane,
                                                       std::function<void()> show) {
    juce::Component::SafePointer<AssistantPane> safe(&pane);
    AssistantCard::Hooks hooks;
    hooks.working = [safe] { return safe != nullptr && safe->busy(); };
    hooks.reply = [safe] { return safe != nullptr ? safe->lastReply() : juce::String(); };
    hooks.stop = [safe] { if (safe != nullptr) safe->stopNow(); };
    hooks.show = std::move(show);
    return std::make_unique<AssistantCard>(pane.lastAsk(), std::move(hooks));
}

class AssistantWindow : public juce::DocumentWindow {
public:
    using Present = std::function<void(std::unique_ptr<juce::Component>)>;

    AssistantWindow(AssistantHost& host, std::function<void()> onPatchEdited, Present present = {}, std::function<void()> openIntegrations = {})
        : juce::DocumentWindow(tr("assistant-pane.ai-assistant", "AI Assistant"), Palette::panel,
                               juce::DocumentWindow::closeButton),
          present_(std::move(present)) {
        setUsingNativeTitleBar(true);
        pane_ = new AssistantPane(host, std::move(onPatchEdited));
        pane_->answeredBy().onOpenIntegrations = std::move(openIntegrations);
        setContentOwned(pane_, true);
        setResizable(true, true);
        setResizeLimits(360, 320, 900, 1400);
        centreWithSize(480, 600);
    }

    void closeButtonPressed() override {
        setVisible(false);
        if (pane_ == nullptr || !pane_->busy() || !present_) return;
        juce::Component::SafePointer<AssistantWindow> safe(this);
        present_(assistantCardFor(*pane_, [safe] {
            if (safe == nullptr) return;
            safe->setVisible(true);
            safe->toFront(true);
        }));
    }

    void visibilityChanged() override {
        juce::DocumentWindow::visibilityChanged();
        if (isVisible() && pane_ != nullptr) pane_->answeredBy().refresh();
    }

    bool keyPressed(const juce::KeyPress& k) override {
        if (isCloseWindowKey(k)) { closeButtonPressed(); return true; }
        return juce::DocumentWindow::keyPressed(k);
    }

    AssistantPane& paneForTest() { return *pane_; }

private:
    Present present_;
    AssistantPane* pane_ = nullptr;
};

}

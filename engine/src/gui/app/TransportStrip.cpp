// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/TransportStrip.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "gui/app/ToolbarLadder.h"
#include "gui/app/TransportTexts.h"
#include "gui/common/UiTicker.h"
#include "gui/editor/ParamRanges.h"
#include "gui/host/EngineHost.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"
#include "io/PatchDocument.h"

namespace hum {

static_assert(TransportStrip::kMinWidth >= 8 + 3 * 26 + 34 + 28 + 8 + 26 + 8 + toolbar::kTempoW,
              "the narrowest timeline window holds the core buttons, the overflow menu and the whole tempo");

namespace {

using C = TransportControl;

constexpr int kIconW = 26;
constexpr int kPlayW = 34;
constexpr int kRecordW = 28;
constexpr int kGap = 8;
constexpr int kClockW = 110;
constexpr int kCoreW = 3 * kIconW + kPlayW + kRecordW;

struct FoldGroup {
    std::array<C, 2> controls;
    int count;
    int width;
};

constexpr std::array<FoldGroup, 4> kFoldFirstToLast{{
    {{C::Panic, C::Panic}, 1, kIconW},
    {{C::Undo, C::Redo}, 2, 2 * kIconW},
    {{C::Click, C::Click}, 1, toolbar::kClickW},
    {{C::Loop, C::Loop}, 1, kIconW},
}};

const char* actionOf(C c) {
    switch (c) {
        case C::GoToStart: return kGoToStartAction;
        case C::PlayFromStart: return kPlayFromStartAction;
        case C::Play: return kPlayAction;
        case C::Stop: return kStopAction;
        case C::Record: return kCaptureAction;
        case C::Loop: return kLoopToggleAction;
        case C::Panic: return kPanicAction;
        case C::Click:
        case C::Undo:
        case C::Redo: return nullptr;
    }
    return nullptr;
}

}

TransportStrip::TransportStrip(EngineHost& host) : host_(host) {
    play_.setLead(true);
    fromStart_.setLead(true);
    for (const auto c : kTransportControls) {
        auto& b = button(c);
        addAndMakeVisible(b);
        b.onClick = [this, c] { press(c); };
    }
    for (const auto c : kTransportControls) {
        if (c == C::Undo || c == C::Redo) continue;
        auto menu = [this, c](juce::Point<int> at) { if (onMenu) onMenu(c, at); };
        if (auto* b = icon(c)) b->onRightClick = menu;
        else click_.onRightClick = menu;
    }
    click_.setColour(juce::TextButton::buttonColourId, Palette::panel);
    click_.setColour(juce::TextButton::buttonOnColourId, Palette::panelLight);
    click_.setColour(juce::TextButton::textColourOffId, Palette::textDim);
    click_.setColour(juce::TextButton::textColourOnId, Palette::accent);
    click_.getProperties().set("flatPill", true);
    addChildComponent(overflow_);
    overflow_.onClick = [this] { showOverflow(); };

    addAndMakeVisible(tempo_);
    tempo_.setSliderStyle(juce::Slider::IncDecButtons);
    tempo_.setRange(kTempoMin, kTempoMax, 0.1);
    tempo_.setTextValueSuffix(" BPM");
    tempo_.setTextBoxStyle(juce::Slider::TextBoxLeft, false, TempoSlider::kNumberW, 22);
    tempo_.setValue(host_.liveTempo(), juce::dontSendNotification);
    tempo_.onValueChange = [this] { host_.performTempo(tempo_.getValue()); };
    tempo_.onPopup = [this](juce::Point<int> at) { if (onTempoMenu) onTempoMenu(at); };

    addAndMakeVisible(tsig_);
    tsig_.get = [this] { return host_.automation().meterAt(host_.positionBeats()); };
    tsig_.set = [this](Meter m) { host_.automation().setTimeSignature(m.beats, m.unit); };
    tsig_.automated = [this] { return host_.automation().meterAutomated(); };
    tsig_.setAutomated = [this](bool on) { host_.automation().setMeterAutomated(on); };

    addAndMakeVisible(clock_);
    applyTexts();
    tickId_ = UiTicker::instance().add([this] { tick(); });
}

TransportStrip::~TransportStrip() { UiTicker::instance().remove(tickId_); }

void TransportStrip::applyTexts() {
    for (const auto c : kTransportControls) button(c).setTooltip(transporttexts::tooltipOf(c));
    click_.setButtonText(transporttexts::clickLabel());
    overflow_.setTooltip(transporttexts::overflow());
}

juce::Button& TransportStrip::button(C c) {
    if (auto* b = icon(c)) return *b;
    return click_;
}

Mappable<IconButton>* TransportStrip::icon(C c) {
    switch (c) {
        case C::GoToStart: return &goStart_;
        case C::PlayFromStart: return &fromStart_;
        case C::Play: return &play_;
        case C::Stop: return &stop_;
        case C::Record: return &record_;
        case C::Loop: return &loop_;
        case C::Undo: return &undo_;
        case C::Redo: return &redo_;
        case C::Panic: return &panic_;
        case C::Click: return nullptr;
    }
    return nullptr;
}

bool TransportStrip::folded(C c) const {
    return std::find(folded_.begin(), folded_.end(), c) != folded_.end();
}

void TransportStrip::paint(juce::Graphics& g) {
    g.setColour(Palette::panel);
    g.fillAll();
    g.setColour(Palette::border);
    g.drawHorizontalLine(getHeight() - 1, 0.0f, (float) getWidth());
}

void TransportStrip::fold(int width) {
    auto needed = [](size_t foldedGroups) {
        int w = kCoreW + kGap + toolbar::kTempoW;
        for (size_t i = foldedGroups; i < kFoldFirstToLast.size(); ++i) w += kFoldFirstToLast[i].width + kGap;
        if (foldedGroups > 0) w += kIconW + kGap;
        return w;
    };
    size_t groups = 0;
    while (groups < kFoldFirstToLast.size() && needed(groups) > width) ++groups;
    folded_.clear();
    for (size_t i = 0; i < groups; ++i)
        for (int k = 0; k < kFoldFirstToLast[i].count; ++k) folded_.push_back(kFoldFirstToLast[i].controls[(size_t) k]);
    for (const auto c : kTransportControls) {
        button(c).setVisible(!folded(c));
        if (folded(c)) button(c).setBounds({});
    }
    overflow_.setVisible(groups > 0);
    if (groups == 0) overflow_.setBounds({});
}

void TransportStrip::resized() {
    auto r = getLocalBounds().reduced(4, 3);
    fold(r.getWidth());
    auto put = [&r](juce::Component& c, int w) { c.setBounds(r.removeFromLeft(w).reduced(1, 0)); };
    auto putIf = [&](C c, int w) { if (!folded(c)) put(button(c), w); };
    put(goStart_, kIconW);
    put(fromStart_, kIconW);
    put(play_, kPlayW);
    put(stop_, kIconW);
    put(record_, kRecordW);
    r.removeFromLeft(kGap);
    putIf(C::Loop, kIconW);
    if (!folded(C::Click)) click_.setBounds(r.removeFromLeft(toolbar::kClickW).reduced(1, 2));
    if (!folded(C::Loop) || !folded(C::Click)) r.removeFromLeft(kGap);
    putIf(C::Undo, kIconW);
    putIf(C::Redo, kIconW);
    if (!folded(C::Undo)) r.removeFromLeft(kGap);
    putIf(C::Panic, kIconW);
    if (!folded(C::Panic)) r.removeFromLeft(kGap);
    if (overflow_.isVisible()) {
        put(overflow_, kIconW);
        r.removeFromLeft(kGap);
    }
    if (r.getWidth() >= toolbar::kTempoW + toolbar::kTsigW + kClockW)
        clock_.setBounds(r.removeFromRight(kClockW));
    else
        clock_.setBounds({});
    put(tempo_, juce::jmin(r.getWidth(), toolbar::kTempoW));
    if (r.getWidth() >= toolbar::kTsigW) put(tsig_, toolbar::kTsigW);
    else tsig_.setBounds({});
}

void TransportStrip::showOverflow() {
    juce::PopupMenu m;
    for (const auto c : folded_) {
        const bool enabled = c == C::Undo ? host_.canUndo() : c == C::Redo ? host_.canRedo() : true;
        const bool ticked = c == C::Click ? host_.metronome() : c == C::Loop && host_.automation().loopEnabled();
        m.addItem(1 + (int) c, transporttexts::menuLabelOf(c), enabled, ticked);
    }
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&overflow_),
                    [safe = juce::Component::SafePointer<TransportStrip>(this)](int picked) {
                        if (safe != nullptr && picked > 0) safe->press((C) (picked - 1));
                    });
}

void TransportStrip::tick() {
    if (!isShowing()) return;
    play_.setOn(host_.isPlaying());
    loop_.setOn(host_.automation().loopEnabled());
    click_.setToggleState(host_.metronome(), juce::dontSendNotification);
    undo_.setEnabled(host_.canUndo());
    redo_.setEnabled(host_.canRedo());
    const bool preRoll = host_.record().preRolling();
    const bool armed = host_.record().armed() || preRoll;
    const bool pending = preRoll || (armed && !host_.isPlaying());
    record_.setOn(armed && (!pending || (++blink_ / 15) % 2 == 0));
    const auto clock = host_.clockNodeName();
    for (const auto c : kTransportControls)
        if (const char* action = actionOf(c))
            if (auto* b = icon(c)) {
                b->setMarks(paramIsControlled(host_, clock, action), false);
                b->setLit(host_.firedRecently(clock, action));
                b->setLearning(host_.isLearnTarget(clock, action));
            }
    clock_.setPosition(host_.positionBar(), host_.positionBeat(), host_.positionSeconds());
    tsig_.repaint();
    if (const double bpm = host_.liveTempo();
        !tempo_.userDragging() && std::abs(tempo_.getValue() - bpm) > 0.01)
        tempo_.setValue(bpm, juce::dontSendNotification);
}

}

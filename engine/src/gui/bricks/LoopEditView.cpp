// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/bricks/LoopEditView.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "core/app/AppPaths.h"
#include "core/library/UserLibrary.h"
#include "gui/common/Localisation.h"
#include "gui/editor/files/FilePick.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"
#include "gui/tracks/WaveformCache.h"

namespace hum {

namespace {
constexpr int kPad = 12;
constexpr int kTitleRow = 26;
constexpr int kBarsRow = 28;
constexpr int kFooter = 24;
constexpr int kBarButton = 64;
constexpr int kFoundButton = 96;
constexpr int kLoopIsWidth = 50;
constexpr int kTempoWidth = 180;
constexpr float kReach = 6.0f;
constexpr int kPollHz = 10;
constexpr float kTitleFont = 15.0f;
constexpr float kBodyFont = 13.0f;

std::string fullPath(BrickHost& host, const std::string& stored) {
    const auto resolved = library::resolve(stored);
    if (resolved.empty() || juce::File::isAbsolutePath(juce::String(resolved))) return resolved;
    const auto folder = host.documentFolder();
    return folder.empty() ? resolved : pathOf(fileAt(folder).getChildFile(juce::String(resolved)));
}

void styleLabel(juce::Label& l, float size, bool bold, juce::Colour ink) {
    l.setFont(juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain));
    l.setColour(juce::Label::textColourId, ink);
    l.setInterceptsMouseClicks(false, false);
}
}

LoopEditView::LoopEditView(BrickHost& host, launch::LoopSlot slot)
    : path_(fullPath(host, slot.file)), model_(host, std::move(slot)) {
    styleLabel(title_, kTitleFont, true, Palette::text);
    styleLabel(loopIs_, kBodyFont, false, Palette::textDim);
    styleLabel(tempo_, kBodyFont, false, Palette::textDim);
    styleLabel(words_, kBodyFont, false, Palette::textDim);
    title_.setText(juce::String(files::stemOf(path_)), juce::dontSendNotification);
    loopIs_.setText(tr("loop-edit.loop-is", "Loop"), juce::dontSendNotification);
    for (std::size_t i = 0; i < bars_.size(); ++i) {
        const int n = launch::kLoopBars[i];
        auto& b = bars_[i];
        b.setButtonText(trn("loop-edit.bars", "{n} bar", "{n} bars", n));
        b.setClickingTogglesState(false);
        b.setColour(juce::TextButton::buttonOnColourId, Palette::accent.withAlpha(alpha::mid));
        b.setColour(juce::TextButton::textColourOnId, Palette::text);
        b.onClick = [this, n] {
            model_.setLoopBars(n, seconds());
            refresh();
        };
        addAndMakeVisible(b);
    }
    found_.setButtonText(tr("loop-edit.found", "Auto"));
    found_.setTooltip(tr("loop-edit.found-tip", "Go back to the loop Setlist found where the file's hits fall"));
    found_.setColour(juce::TextButton::buttonOnColourId, Palette::accent.withAlpha(alpha::mid));
    found_.setColour(juce::TextButton::textColourOnId, Palette::text);
    found_.onClick = [this] {
        model_.useFound();
        refresh();
    };
    for (auto* l : {&title_, &loopIs_, &tempo_, &words_}) addAndMakeVisible(*l);
    addAndMakeVisible(found_);
    WaveformCache::instance().get(path_, [safe = juce::Component::SafePointer<LoopEditView>(this)] {
        if (safe != nullptr) safe->refresh();
    });
    setSize(kWidth, kHeight);
    refresh();
    startTimerHz(kPollHz);
}

LoopEditView::~LoopEditView() { stopTimer(); }

double LoopEditView::seconds() const {
    const auto* peaks = WaveformCache::instance().get(path_, nullptr);
    if (peaks == nullptr || !peaks->ready || peaks->fileSampleRate <= 0.0) return 0.0;
    return (double) peaks->sourceSamples / peaks->fileSampleRate;
}

void LoopEditView::resized() {
    auto r = getLocalBounds().reduced(kPad);
    auto top = r.removeFromTop(kTitleRow);
    found_.setBounds(top.removeFromRight(kFoundButton));
    title_.setBounds(top);
    r.removeFromTop(kPad / 2);
    auto row = r.removeFromTop(kBarsRow);
    loopIs_.setBounds(row.removeFromLeft(kLoopIsWidth));
    for (auto& b : bars_) {
        b.setBounds(row.removeFromLeft(kBarButton).reduced(2, 0));
    }
    tempo_.setBounds(row.removeFromRight(kTempoWidth));
    words_.setBounds(r.removeFromBottom(kFooter));
}

juce::Rectangle<float> LoopEditView::waveArea() const {
    return getLocalBounds()
        .reduced(kPad)
        .withTrimmedTop(kTitleRow + kPad / 2 + kBarsRow + kPad)
        .withTrimmedBottom(kFooter + kPad / 2)
        .toFloat();
}

float LoopEditView::xAt(double beat) const {
    const auto r = waveArea();
    const double total = model_.fileBeats(seconds());
    if (total <= 0.0) return r.getX();
    return r.getX() + (float) (beat / total) * r.getWidth();
}

double LoopEditView::beatAt(float x) const {
    const auto r = waveArea();
    const double total = model_.fileBeats(seconds());
    if (total <= 0.0 || r.getWidth() <= 0.0f) return 0.0;
    return std::clamp((double) ((x - r.getX()) / r.getWidth()) * total, 0.0, total);
}

LoopEditView::Grab LoopEditView::grabAt(juce::Point<float> p) const {
    const double secs = seconds();
    if (model_.fileBeats(secs) <= 0.0 || !waveArea().expanded(kReach, 0.0f).contains(p)) return Grab::None;
    const auto span = model_.span(secs);
    const float a = std::abs(p.x - xAt(span.start)), b = std::abs(p.x - xAt(span.end()));
    if (std::min(a, b) <= kReach) return b <= a ? Grab::End : Grab::Start;
    return p.x > xAt(span.start) && p.x < xAt(span.end()) ? Grab::Body : Grab::None;
}

void LoopEditView::mouseMove(const juce::MouseEvent& e) {
    const auto g = grabAt(e.position);
    if (g == hover_) return;
    hover_ = g;
    setMouseCursor(g == Grab::Body ? juce::MouseCursor::DraggingHandCursor
                   : g == Grab::None ? juce::MouseCursor::NormalCursor
                                     : juce::MouseCursor::LeftRightResizeCursor);
    repaint();
}

void LoopEditView::mouseExit(const juce::MouseEvent&) {
    if (hover_ == Grab::None) return;
    hover_ = Grab::None;
    repaint();
}

void LoopEditView::mouseDown(const juce::MouseEvent& e) {
    grab_ = grabAt(e.position);
    if (grab_ == Grab::None) return;
    model_.beginEdit();
    from_ = model_.span(seconds());
    grabBeat_ = beatAt(e.position.x);
}

void LoopEditView::mouseDrag(const juce::MouseEvent& e) {
    if (grab_ == Grab::None) return;
    dragTo(e.position.x, e.mods.isShiftDown());
}

void LoopEditView::mouseUp(const juce::MouseEvent&) { grab_ = Grab::None; }

void LoopEditView::dragTo(float x, bool fine) {
    const double secs = seconds();
    const double total = model_.fileBeats(secs);
    const double step = fine ? launch::kFineSnap : launch::kBeatSnap;
    const double at = beatAt(x);
    const double snapped = at >= total - step * 0.5 ? total : launch::snapTo(at, step);
    launch::LoopSpan to = from_;
    if (grab_ == Grab::Start) {
        to.start = std::min(snapped, from_.end() - step);
        to.beats = from_.end() - to.start;
    } else if (grab_ == Grab::End) {
        to.beats = std::max(snapped, from_.start + step) - from_.start;
    } else {
        to.start = std::clamp(from_.start + launch::snapTo(at - grabBeat_, step), 0.0, total - from_.beats);
    }
    model_.setSpan(to, secs);
    refresh();
}

void LoopEditView::timerCallback() { refresh(); }

void LoopEditView::refresh() {
    const double secs = seconds();
    const double bpm = model_.bpm();
    const auto span = model_.span(secs);
    const auto seen = juce::String(secs, 4) + "|" + juce::String(bpm, 4) + "|" + juce::String(span.start, 4) + "|"
                    + juce::String(span.beats, 4) + "|" + juce::String(model_.beatsPerBar(), 2)
                    + (model_.found() ? "|f" : "|p");
    if (seen.toStdString() == seen_) return;
    seen_ = seen.toStdString();
    const int fits = model_.loopBars(secs);
    for (std::size_t i = 0; i < bars_.size(); ++i) {
        const int n = launch::kLoopBars[i];
        bars_[i].setToggleState(n == fits, juce::dontSendNotification);
        bars_[i].setEnabled(model_.canSetLoopBars(n, secs));
    }
    found_.setToggleState(model_.found(), juce::dontSendNotification);
    tempo_.setText(bpm > 0.0 ? tr("loop-edit.part-tempo", "Part tempo {bpm} BPM", {{"bpm", plainNumber(bpm)}})
                             : tr("loop-edit.part-tempo-unknown", "Part tempo not known yet"),
                   juce::dontSendNotification);
    tempo_.setJustificationType(juce::Justification::centredRight);
    words_.setText(spanWords(), juce::dontSendNotification);
    repaint();
}

}

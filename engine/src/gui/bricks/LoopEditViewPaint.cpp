// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/bricks/LoopEditView.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "gui/common/Localisation.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"
#include "gui/tracks/WaveformCache.h"

namespace hum {

namespace {
constexpr float kRuler = 18.0f;
constexpr float kCorner = 4.0f;
constexpr float kLabelFont = 11.0f;
constexpr float kLeastBeatGap = 6.0f;
constexpr float kLeastLabelGap = 26.0f;
constexpr float kEdge = 2.0f;
constexpr float kFlagW = 8.0f;
constexpr float kWholeTolerance = 1.0e-6f;

bool whole(double v) { return std::abs(v - std::round(v)) < kWholeTolerance; }
}

juce::String LoopEditView::plainNumber(double v) {
    auto s = juce::String(v, 2);
    if (s.containsChar('.')) s = s.trimCharactersAtEnd("0").trimCharactersAtEnd(".");
    return s;
}

juce::String LoopEditView::lengthWords(double beats) const {
    const double bars = beats / model_.beatsPerBar();
    if (whole(bars)) return trn("loop-edit.bars", "{n} bar", "{n} bars", (long long) std::llround(bars));
    if (whole(beats)) return trn("loop-edit.beats", "{n} beat", "{n} beats", (long long) std::llround(beats));
    return tr("loop-edit.part-beats", "{n} beats", {{"n", plainNumber(beats)}});
}

juce::String LoopEditView::spanWords() const {
    const double secs = seconds();
    if (secs <= 0.0) return tr("loop-edit.reading", "Reading the file...");
    if (model_.fileBeats(secs) <= 0.0)
        return tr("loop-edit.part-no-tempo", "This part's tempo is not known yet: make it its row's Master Tempo, then type one from the row button's right-click menu.");
    const auto span = model_.span(secs);
    if (model_.found() && model_.wholeFile(secs))
        return tr("loop-edit.plays-whole", "Plays the whole file, {length}. Drag an edge to repeat part of it.",
                  {{"length", lengthWords(span.beats)}});
    if (model_.found())
        return tr("loop-edit.plays-found", "Repeats {length}, found where the file's hits fall. Drag an edge to change it.",
                  {{"length", lengthWords(span.beats)}});
    const double bpb = model_.beatsPerBar();
    const double bar = std::floor(span.start / bpb + kWholeTolerance);
    return tr("loop-edit.plays-part", "Repeats {length} from bar {bar}, beat {beat}. Hold Shift for quarter beats.",
              {{"length", lengthWords(span.beats)},
               {"bar", juce::String((int) bar + 1)},
               {"beat", plainNumber(span.start - bar * bpb + 1.0)}});
}

void LoopEditView::paint(juce::Graphics& g) {
    g.fillAll(Palette::background);
    const auto r = waveArea();
    g.setColour(Palette::panel.darker(0.2f));
    g.fillRoundedRectangle(r, kCorner);
    const double secs = seconds();
    const double total = model_.fileBeats(secs);
    const auto span = model_.span(secs);
    const auto wave = r.withTrimmedTop(kRuler);
    paintWave(g, wave, span, total);
    if (total <= 0.0) return;
    paintRuler(g, r.withHeight(kRuler), total);
    paintLoop(g, r, span);
}

void LoopEditView::paintRuler(juce::Graphics& g, juce::Rectangle<float> r, double total) const {
    const auto wave = waveArea().withTrimmedTop(kRuler);
    const double bpb = model_.beatsPerBar();
    const float perBeat = (float) (wave.getWidth() / total);
    const float perBar = perBeat * (float) bpb;
    int labelEvery = 1;
    while (perBar * (float) labelEvery < kLeastLabelGap) labelEvery *= 2;
    g.setFont(juce::FontOptions(kLabelFont));
    for (int b = 0; b <= (int) std::ceil(total); ++b) {
        const float x = xAt((double) b);
        const bool barLine = whole((double) b / bpb);
        if (!barLine && perBeat < kLeastBeatGap) continue;
        g.setColour(Palette::border.withAlpha(barLine ? alpha::mid : alpha::veil));
        g.drawVerticalLine((int) x, wave.getY(), wave.getBottom());
        if (!barLine) continue;
        const int bar = (int) std::llround(b / bpb);
        if (bar % labelEvery != 0 || (double) b >= total) continue;
        g.setColour(Palette::textDim);
        g.drawText(juce::String(bar + 1), juce::Rectangle<float>(x + 3.0f, r.getY(), kLeastLabelGap, r.getHeight()),
                   juce::Justification::centredLeft);
    }
}

void LoopEditView::paintWave(juce::Graphics& g, juce::Rectangle<float> r, const launch::LoopSpan& span,
                             double total) const {
    const auto* peaks = WaveformCache::instance().get(path_, nullptr);
    if (peaks == nullptr || !peaks->ready || peaks->hi.empty() || peaks->sourceSamples <= 0) return;
    const auto bins = peaks->hi.size();
    const float midY = r.getCentreY(), halfH = r.getHeight() * 0.45f;
    const auto xOfBin = [&](std::size_t i) {
        return r.getX() + r.getWidth() * (float) ((double) (i * (std::size_t) peaks->binSamples)
                                                  / (double) peaks->sourceSamples);
    };
    juce::Path shape;
    shape.startNewSubPath(xOfBin(0), midY - peaks->hi[0] * halfH);
    for (std::size_t i = 1; i < bins; ++i) shape.lineTo(xOfBin(i), midY - peaks->hi[i] * halfH);
    shape.lineTo(r.getRight(), midY);
    for (std::size_t i = bins; i-- > 0;) shape.lineTo(xOfBin(i), midY - peaks->lo[i] * halfH);
    shape.closeSubPath();
    g.setColour(Palette::accent.withAlpha(alpha::muted));
    g.fillPath(shape);
    if (total <= 0.0) return;
    g.saveState();
    g.reduceClipRegion(juce::Rectangle<float>(xAt(span.start), r.getY(), xAt(span.end()) - xAt(span.start),
                                              r.getHeight()).toNearestInt());
    g.setColour(Palette::accent.withAlpha(alpha::heavy));
    g.fillPath(shape);
    g.restoreState();
}

void LoopEditView::paintLoop(juce::Graphics& g, juce::Rectangle<float> r, const launch::LoopSpan& span) const {
    const float x0 = xAt(span.start), x1 = xAt(span.end());
    g.setColour(Palette::accent.withAlpha(alpha::mist));
    g.fillRect(juce::Rectangle<float>(x0, r.getY(), x1 - x0, r.getHeight()));
    const auto edge = [&](float x, bool lit, bool left) {
        g.setColour(Palette::accent.withAlpha(lit ? 1.0f : alpha::strong));
        g.fillRect(juce::Rectangle<float>(x - kEdge * 0.5f, r.getY(), kEdge, r.getHeight()));
        juce::Path flag;
        const float tip = left ? x + kFlagW : x - kFlagW;
        flag.addTriangle(x, r.getY(), tip, r.getY(), x, r.getY() + kRuler);
        g.fillPath(flag);
    };
    edge(x0, hover_ == Grab::Start || grab_ == Grab::Start, true);
    edge(x1, hover_ == Grab::End || grab_ == Grab::End, false);
}

}

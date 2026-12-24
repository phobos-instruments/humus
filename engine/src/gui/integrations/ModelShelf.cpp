// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/ModelShelf.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include "gui/common/Localisation.h"
#include "gui/integrations/ModelDownloads.h"
#include "gui/integrations/ModelWords.h"
#include "gui/sheet/SheetButton.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr float kCorner = 8.0f;
constexpr float kRowCorner = 6.0f;
constexpr float kNameFont = 14.0f;
constexpr float kSmallFont = 11.5f;
constexpr int kMarkW = 40;
constexpr int kActionH = 26;
constexpr int kPad = 12;
constexpr int kGapW = 10;
constexpr float kRing = 15.0f;
constexpr float kTrackH = 3.0f;

int widthOf(const juce::String& text, float size) {
    return juce::roundToInt(std::ceil(juce::GlyphArrangement::getStringWidth(juce::FontOptions(size), text)));
}

juce::String shareDone(double fraction) { return juce::String(juce::roundToInt(fraction * 100.0)) + "%"; }

void drawRing(juce::Graphics& g, juce::Point<float> centre, bool chosen, bool over) {
    const auto ring = juce::Rectangle<float>(kRing, kRing).withCentre(centre);
    g.setColour(chosen ? Palette::accent : over ? Palette::textDim : Palette::border.brighter(0.25f));
    g.drawEllipse(ring, chosen ? 2.0f : 1.3f);
    if (chosen) g.fillEllipse(ring.reduced(4.2f));
}

void drawArrow(juce::Graphics& g, juce::Point<float> c) {
    juce::Path p;
    p.startNewSubPath(c.x, c.y - 6.0f);
    p.lineTo(c.x, c.y + 2.5f);
    p.startNewSubPath(c.x - 3.8f, c.y - 1.2f);
    p.lineTo(c.x, c.y + 2.6f);
    p.lineTo(c.x + 3.8f, c.y - 1.2f);
    p.startNewSubPath(c.x - 5.5f, c.y + 6.5f);
    p.lineTo(c.x + 5.5f, c.y + 6.5f);
    g.setColour(Palette::textDim.withAlpha(alpha::strong));
    g.strokePath(p, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

}

class ModelShelf::Row : public juce::Button {
public:
    Row(Option option, bool sure) : juce::Button(juce::String(option.title)), option_(std::move(option)), sure_(sure) {
        action_.onClick = [this] {
            if (act_) act_();
        };
        page_.onClick = [this] { juce::URL(juce::String(option_.page)).launchInDefaultBrowser(); };
        addChildComponent(action_);
        addChildComponent(page_);
    }

    const Option& option() const { return option_; }
    juce::TextButton* action() { return action_.isVisible() ? &action_ : nullptr; }
    juce::String words() const { return juce::String(option_.title) + " / " + under() + " / " + state(); }
    bool cut() const {
        const int stateW = widthOf(state(), kSmallFont), room = words_.getWidth() - stateW - kGapW;
        return stateW > words_.getWidth() / 2 || widthOf(under(), kSmallFont) > room || widthOf(juce::String(option_.title), kNameFont) > room;
    }
    bool pickable() const { return sure_ && option_.runs && !running() && (option_.downloaded != Downloaded::No || !option_.canDownload); }

    void show(const ModelDownload* download, bool chosen, bool mayDownload, std::function<void()> start, std::function<void()> stop) {
        fraction_ = download != nullptr && download->running ? std::max(0.0, download->fraction) : -1.0;
        known_ = download != nullptr && download->fraction >= 0.0;
        failed_ = download != nullptr && !download->running && !download->problem.empty() && option_.downloaded != Downloaded::Yes;
        chosen_ = chosen;
        const bool offers = !running() && option_.runs && option_.canDownload && option_.downloaded == Downloaded::No;
        action_.setButtonText(running() ? tr("model.stop", "Stop") : failed_ ? tr("model.try-again", "Try again") : tr("model.download", "Download"));
        action_.setVisible(running() || offers);
        action_.setEnabled(mayDownload);
        page_.setVisible(failed_ && !option_.page.empty());
        act_ = running() ? std::move(stop) : std::move(start);
        setTitle(words());
        setMouseCursor(pickable() && !chosen_ ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        resized();
        repaint();
    }

    void paintButton(juce::Graphics& g, bool over, bool) override {
        const auto r = getLocalBounds().toFloat().reduced(4.0f, 2.0f);
        const bool lit = (over || hasKeyboardFocus(false)) && pickable();
        if (chosen_ || lit) {
            g.setColour(chosen_ ? Palette::panelLight : Palette::panelLight.withAlpha(alpha::dim));
            g.fillRoundedRectangle(r, kRowCorner);
        }
        if (running()) paintProgress(g, r);
        const juce::Point<float> mark(r.getX() + (float) kMarkW * 0.5f, r.getCentreY());
        if (chosen_ || pickable()) drawRing(g, mark, chosen_, lit);
        else if (sure_ && option_.runs) drawArrow(g, mark);
        paintWords(g);
    }

    void resized() override {
        auto r = getLocalBounds().reduced(kPad, 0);
        for (auto* b : {&action_, &page_}) {
            if (!b->isVisible()) continue;
            b->setBounds(r.removeFromRight(b->bestWidth()).withSizeKeepingCentre(b->bestWidth(), kActionH));
            r.removeFromRight(8);
        }
        words_ = r.withTrimmedLeft(kMarkW - kPad + 4);
    }

private:
    bool running() const { return fraction_ >= 0.0; }

    juce::String under() const {
        if (failed_) return tr("model.not-finished", "It did not download");
        return juce::String(option_.about);
    }

    juce::String state() const {
        if (running()) {
            if (!known_) return tr("model.starting", "Starting...");
            if (option_.bytes <= 0.0) return shareDone(fraction_);
            return tr("model.done-of", "{done} of {size}", {{"done", downloadSize(option_.bytes * fraction_)}, {"size", downloadSize(option_.bytes)}});
        }
        if (!option_.runs) return option_.needs.empty() ? tr("model.not-here", "Does not run here") : juce::String(option_.needs);
        if (option_.inMemory) return tr("model.state-in-memory", "In memory");
        if (!sure_) return {};
        if (chosen_ && option_.downloaded != Downloaded::No) return tr("model.in-use", "In use");
        if (option_.downloaded == Downloaded::Yes) return tr("model.here", "Downloaded");
        if (option_.bytes > 0.0) return downloadSize(option_.bytes);
        return {};
    }

    void paintProgress(juce::Graphics& g, juce::Rectangle<float> r) const {
        const auto track = r.withTop(r.getBottom() - kTrackH);
        juce::Path shape;
        shape.addRoundedRectangle(r, kRowCorner);
        const juce::Graphics::ScopedSaveState keep(g);
        g.reduceClipRegion(shape);
        const float done = (float) std::min(1.0, fraction_);
        const auto filled = r.withWidth(r.getWidth() * done);
        g.setGradientFill(juce::ColourGradient(Palette::accent.withAlpha(alpha::wash), filled.getX(), 0.0f,
                                               Palette::accent.withAlpha(alpha::veil), std::max(filled.getRight(), filled.getX() + 1.0f), 0.0f, false));
        g.fillRect(filled);
        g.setColour(Palette::border.withAlpha(alpha::mid));
        g.fillRect(track);
        g.setColour(Palette::accent);
        g.fillRect(track.withWidth(track.getWidth() * done));
    }

    void paintWords(juce::Graphics& g) const {
        auto r = words_;
        const bool dim = !option_.runs;
        g.setFont(juce::FontOptions(kSmallFont));
        const bool live = sure_ && chosen_ && !running() && option_.runs && option_.downloaded != Downloaded::No;
        g.setColour(live ? Palette::accent : running() ? Palette::text : Palette::textDim);
        const auto right = state();
        g.drawText(right, r.removeFromRight(std::min(widthOf(right, kSmallFont), r.getWidth() / 2)), juce::Justification::centredRight, true);
        r.removeFromRight(kGapW);
        const auto below = under();
        auto name = below.isEmpty() ? r : r.withTrimmedTop(7).removeFromTop(18);
        g.setColour(dim ? Palette::textDim : Palette::text);
        g.setFont(juce::FontOptions(kNameFont).withStyle(chosen_ ? "Bold" : "Regular"));
        g.drawText(juce::String(option_.title), name, juce::Justification::centredLeft, true);
        if (below.isEmpty()) return;
        g.setFont(juce::FontOptions(kSmallFont));
        g.setColour(failed_ ? Palette::warnAmber() : Palette::textDim.withAlpha(dim ? alpha::strong : 1.0f));
        g.drawText(below, r.withTrimmedTop(25).withHeight(15), juce::Justification::centredLeft, true);
    }

    Option option_;
    SheetButton action_{{}}, page_{tr("model.page", "Open its page")};
    std::function<void()> act_;
    juce::Rectangle<int> words_;
    double fraction_ = -1.0;
    bool known_ = false, failed_ = false, chosen_ = false;
    bool sure_;
};

ModelShelf::ModelShelf() {
    viewport_.setViewedComponent(&list_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);
}

ModelShelf::~ModelShelf() = default;

void ModelShelf::setOptions(const std::vector<Option>& options, bool sure) {
    shelf_.clear();
    sure_ = sure;
    for (const auto& o : options) {
        auto r = std::make_unique<Row>(o, sure);
        r->onClick = [this, raw = r.get()] {
            if (raw->pickable() && onPick) onPick(raw->option().value);
        };
        list_.addAndMakeVisible(*r);
        shelf_.push_back(std::move(r));
    }
    if (!sized_ && !options.empty()) rows_ = juce::jlimit(kFewestRows, kMostRows, (int) options.size());
    sized_ = true;
    layOutRows();
    refresh();
}

ModelShelf::Row* ModelShelf::row(const std::string& option) const {
    for (const auto& r : shelf_)
        if (r->option().value == option) return r.get();
    return nullptr;
}

void ModelShelf::setChosen(const std::string& option) {
    chosen_ = option;
    refresh();
}

void ModelShelf::letDownload(bool can) {
    mayDownload_ = can;
    refresh();
}

void ModelShelf::refresh() {
    for (const auto& r : shelf_) {
        const auto value = r->option().value;
        r->show(find_ ? find_(value) : nullptr, value == chosen_, mayDownload_,
                [this, value] { if (onDownload) onDownload(value); }, [this, value] { if (onStop) onStop(value); });
    }
}

void ModelShelf::setWaiting(const juce::String& words) {
    if (waiting_ == words) return;
    waiting_ = words;
    repaint();
}

void ModelShelf::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat();
    g.setColour(Palette::panel);
    g.fillRoundedRectangle(r, kCorner);
    if (!shelf_.empty()) return;
    g.setColour(Palette::textDim);
    g.setFont(juce::FontOptions(kSmallFont + 1.0f));
    g.drawFittedText(waiting_, getLocalBounds().reduced(kPad * 2), juce::Justification::centred, 2);
}

void ModelShelf::layOutRows() {
    const int n = (int) shelf_.size();
    const bool scrolls = n > rows_;
    list_.setSize(std::max(0, viewport_.getWidth() - (scrolls ? viewport_.getScrollBarThickness() : 0)), n * kRowH);
    for (int i = 0; i < n; ++i) shelf_[(std::size_t) i]->setBounds(0, i * kRowH, list_.getWidth(), kRowH);
}

void ModelShelf::resized() {
    viewport_.setBounds(getLocalBounds());
    layOutRows();
}

juce::StringArray ModelShelf::wordsForTest() const {
    juce::StringArray out;
    for (const auto& r : shelf_) out.add(r->words());
    return out;
}

juce::StringArray ModelShelf::cutForTest() const {
    juce::StringArray out;
    for (const auto& r : shelf_)
        if (r->cut()) out.add(r->words());
    return out;
}

juce::TextButton* ModelShelf::actionForTest(const std::string& option) const {
    auto* r = row(option);
    return r != nullptr ? r->action() : nullptr;
}

void ModelShelf::clickForTest(const std::string& option) {
    if (auto* r = row(option)) r->onClick();
}

}

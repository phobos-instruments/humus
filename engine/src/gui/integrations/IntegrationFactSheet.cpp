// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationFactSheet.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "gui/common/Localisation.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr int kLabelW = 120;
constexpr int kRowGap = 8;
constexpr int kSectionGap = 14;
constexpr float kNameFont = 15.0f;
constexpr float kTextFont = 12.0f;
constexpr float kLabelFont = 11.5f;

juce::Font monoFont() { return juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), kLabelFont, juce::Font::plain)); }

juce::TextLayout layoutOf(const juce::String& text, const juce::Font& font, juce::Colour colour, int width) {
    juce::AttributedString a;
    a.setWordWrap(juce::AttributedString::byWord);
    a.append(text, font, colour);
    juce::TextLayout layout;
    layout.createLayout(a, (float) width);
    return layout;
}

int heightOf(const juce::TextLayout& layout) { return (int) std::ceil(layout.getHeight()); }

}

IntegrationFactSheet::IntegrationFactSheet(const Summary& summary, juce::String heading, bool choosable)
    : summary_(summary), heading_(std::move(heading)), permissions_(summary.permissions, choosable) {
    addAndMakeVisible(permissions_);
}

void IntegrationFactSheet::addBlock(const juce::String& text, const juce::Font& font, juce::Colour colour, juce::Rectangle<int> area) {
    blocks_.push_back({area.toFloat(), layoutOf(text, font, colour, area.getWidth())});
}

int IntegrationFactSheet::addFacts(const std::vector<Fact>& facts, int width, int y) {
    const int valueW = width - kLabelW;
    const auto labelFont = juce::Font(juce::FontOptions(kLabelFont));
    for (const auto& f : facts) {
        const auto font = f.mono ? monoFont() : juce::Font(juce::FontOptions(kTextFont));
        const auto h = std::max(heightOf(layoutOf(f.value, font, Palette::text, valueW)),
                                heightOf(layoutOf(f.label, labelFont, Palette::textDim, kLabelW - kRowGap)));
        addBlock(f.label, labelFont, Palette::textDim, {kPad, y, kLabelW - kRowGap, h});
        addBlock(f.value, font, Palette::text, {kPad + kLabelW, y, valueW, h});
        y += h + kRowGap;
    }
    return y;
}

int IntegrationFactSheet::layoutTo(int width) {
    blocks_.clear();
    const int inner = width - 2 * kPad;
    int y = kPad;
    const auto nameFont = juce::Font(juce::FontOptions(kNameFont).withStyle("Bold"));
    const auto name = layoutOf(heading_, nameFont, Palette::text, inner);
    addBlock(heading_, nameFont, Palette::text, {kPad, y, inner, heightOf(name)});
    y += heightOf(name) + kRowGap;
    if (summary_.warning.isNotEmpty()) {
        const auto font = juce::Font(juce::FontOptions(kTextFont));
        const auto colour = summary_.runsAProgram ? Palette::warnAmber() : Palette::textDim;
        const auto h = heightOf(layoutOf(summary_.warning, font, colour, inner));
        addBlock(summary_.warning, font, colour, {kPad, y, inner, h});
        y += h + kSectionGap;
    }
    y = addFacts(summary_.about, inner, y) + kSectionGap - kRowGap;
    const auto titleFont = juce::Font(juce::FontOptions(kTextFont).withStyle("Bold"));
    const auto title = tr("integrations.permissions", "Permissions");
    const auto titleH = heightOf(layoutOf(title, titleFont, Palette::text, inner));
    addBlock(title, titleFont, Palette::text, {kPad, y, inner, titleH});
    y += titleH + kRowGap / 2;
    if (summary_.permissions.empty()) {
        const auto font = juce::Font(juce::FontOptions(kTextFont));
        const auto h = heightOf(layoutOf(asksNothing(), font, Palette::textDim, inner));
        addBlock(asksNothing(), font, Palette::textDim, {kPad, y, inner, h});
        y += h;
    }
    permissions_.setTopLeftPosition(kPad, y);
    y += permissions_.layoutTo(inner) + kSectionGap;
    y = addFacts(summary_.facts, inner, y);
    setSize(width, y + kPad - kRowGap);
    return getHeight();
}

void IntegrationFactSheet::paint(juce::Graphics& g) {
    for (const auto& b : blocks_) b.layout.draw(g, b.area);
}

}

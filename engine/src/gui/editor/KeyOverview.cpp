// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/editor/KeyOverview.h"

#include <string_view>

#include "gui/editor/Faceplate.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {
constexpr float kBadgeHeight = 15.0f;
constexpr float kBadgeFont = 10.5f;
constexpr float kBadgePad = 5.0f;
constexpr float kBadgeInset = 2.0f;
constexpr float kBadgeRadius = 4.0f;
constexpr float kWaitingAlpha = 0.4f;
constexpr std::string_view kKeySeparator = ", ";

bool allWait(const std::vector<std::string>& keys) {
    const auto& waits = KeyOverview::instance().waits;
    if (!waits) return false;
    for (const auto& key : keys)
        if (!waits(key)) return false;
    return true;
}

juce::String joined(const std::vector<std::string>& keys) {
    juce::String text;
    for (const auto& key : keys) {
        if (text.isNotEmpty()) text << juce::String(std::string(kKeySeparator));
        text << juce::String(key);
    }
    return text;
}

juce::String fitted(const std::vector<std::string>& keys, const juce::Font& font, float room) {
    const auto all = joined(keys);
    if (keys.size() < 2 || juce::GlyphArrangement::getStringWidth(font, all) + 2.0f * kBadgePad <= room)
        return all;
    return juce::String(keys.front()) + " +" + juce::String((int) keys.size() - 1);
}
}

KeyOverview& KeyOverview::instance() {
    static KeyOverview overview;
    return overview;
}

void KeyOverview::setShown(bool on) {
    shown_ = on;
    auto& desktop = juce::Desktop::getInstance();
    for (int i = 0; i < desktop.getNumComponents(); ++i)
        if (auto* c = desktop.getComponent(i)) c->repaint();
}

void paintKeyBadges(juce::Graphics& g, const std::string& organism, const Faceplate& face) {
    const auto& overview = KeyOverview::instance();
    if (!overview.shown() || !overview.keysOf) return;
    const juce::Font font(juce::FontOptions(kBadgeFont, juce::Font::bold));
    g.setFont(font);
    for (const auto& [param, keys] : overview.keysOf(organism)) {
        const auto placed = face.placedBounds(param);
        if (!placed || keys.empty()) continue;
        const auto text = fitted(keys, font, (float) placed->w);
        const float w = juce::GlyphArrangement::getStringWidth(font, text) + 2.0f * kBadgePad;
        const juce::Rectangle<float> badge((float) placed->right() - w - kBadgeInset,
                                           (float) placed->y + kBadgeInset, w, kBadgeHeight);
        const float alpha = allWait(keys) ? kWaitingAlpha : 1.0f;
        g.setColour(Palette::accent.withMultipliedAlpha(alpha));
        g.fillRoundedRectangle(badge, kBadgeRadius);
        g.setColour(Palette::background.withMultipliedAlpha(alpha));
        g.drawText(text, badge, juce::Justification::centred, false);
    }
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/bricks/ItemNextBrick.h"

#include "gui/bricks/FamilyTint.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {
constexpr float kLabelFont = 11.0f;
constexpr float kNameFont = 15.0f;
constexpr int kLabelHeight = 14, kNameHeight = 20;
}

ItemNextBrick::ItemNextBrick(BrickHost& host, std::string organism, const Bindings& bound,
                             const LayoutSpec::Control& spec)
    : PolledBrick(host, organism, 2),
      model_(host, {organism, bound(bind::kList), {}, spec.extraOr("item")}, lists::runnerFor(spec.extraOr("runs"), host, organism)),
      label_(juce::String(spec.label)), width_(spec.w), height_(spec.h) {
    setInterceptsMouseClicks(false, false);
    shown_ = model_.nextLine();
}

void ItemNextBrick::reloadValues() { poll(); }

void ItemNextBrick::poll() {
    auto now = model_.nextLine();
    if (now == shown_) return;
    shown_ = std::move(now);
    repaint();
}

void ItemNextBrick::paint(juce::Graphics& g) {
    auto r = getLocalBounds();
    const int top = (r.getHeight() - kLabelHeight - kNameHeight) / 2;
    r.removeFromTop(juce::jmax(0, top));
    g.setColour(Palette::textDim);
    g.setFont(juce::FontOptions(kLabelFont));
    g.drawText(label_, r.removeFromTop(kLabelHeight), juce::Justification::centredLeft, true);
    g.setColour(familyTint(host_, name_));
    g.setFont(juce::FontOptions(kNameFont, juce::Font::bold));
    g.drawText(juce::String(shown_), r.removeFromTop(kNameHeight), juce::Justification::centredLeft, true);
}

}

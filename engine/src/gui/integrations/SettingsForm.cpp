// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/SettingsForm.h"

#include <algorithm>
#include <memory>
#include <utility>

#include "core/integrations/Contributes.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/IntegrationRuntime.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/sheet/WrappedText.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr float kSmallFont = 12.0f;
constexpr int kLineH = 20;
constexpr int kMoreLineH = 15;
constexpr int kTextW = SettingsForm::kWidth - 2 * SettingsForm::kMargin;
constexpr int kGap = 12;
constexpr int kStatusH = 36;
constexpr int kButtonH = 28;
constexpr int kLongestAnswer = 400;

void styleSmall(juce::Label& l, juce::Colour colour) {
    l.setColour(juce::Label::textColourId, colour);
    l.setFont(juce::FontOptions(kSmallFont));
    l.setMinimumHorizontalScale(1.0f);
    l.setJustificationType(juce::Justification::topLeft);
}

int heightOf(const juce::Label& l) { return wrappedHeight(l, kTextW, kLineH, kMoreLineH); }

}

SettingsForm::SettingsForm(Installed installed, IntegrationRuntime* runtime)
    : installed_(std::move(installed)),
      banner_(installed_.manifest.id, juce::String(installed_.manifest.name), juce::String(installed_.manifest.description)),
      fields_(installed_.manifest, SettingFieldList::everyKeyOf(installed_.manifest), runtime, SettingFieldList::Shape::Sheet) {
    const auto& m = installed_.manifest;
    addAndMakeVisible(banner_);
    styleSmall(reason_, Palette::accent);
    addChildComponent(reason_);
    fields_.onSaved = [this](const std::string& key) { if (onSaved) onSaved(key); };
    fields_.onAsked = [this] { if (onAsked) onAsked(); };
    fields_.onChanged = [this] { fit(); };
    aiClients_.setButtonText(tr("settings.ai-clients-may", "AI clients may use this"));
    aiClients_.setColour(juce::ToggleButton::tickColourId, Palette::accent);
    aiClients_.setToggleState(IntegrationSettings::aiClientsMay(integration()), juce::dontSendNotification);
    aiClients_.onClick = [this] { IntegrationSettings::letAiClients(integration(), aiClients_.getToggleState()); };
    addChildComponent(aiClients_);
    aiClientsNote_.setText(tr("settings.ai-clients-cost", "Each use is paid from your account, and an AI client can ask with no window open."),
                           juce::dontSendNotification);
    styleSmall(aiClientsNote_, Palette::textDim);
    addChildComponent(aiClientsNote_);
    viewport_.setViewedComponent(&fields_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);
    for (const auto& b : m.contributes.buttons) {
        auto button = std::make_unique<SheetButton>(juce::String(b.title));
        button->onClick = [this, b] { press(b); };
        button->setEnabled(runtime != nullptr);
        addAndMakeVisible(*button);
        buttons_.push_back(std::move(button));
    }
    styleSmall(status_, Palette::textDim);
    addAndMakeVisible(status_);
    fit();
}

SettingsForm::~SettingsForm() = default;

void SettingsForm::setReason(const juce::String& reason) {
    reason_.setText(reason, juce::dontSendNotification);
    reason_.setVisible(reason.isNotEmpty());
    fit();
}

void SettingsForm::reread() {
    fields_.reread();
    aiClients_.setToggleState(IntegrationSettings::aiClientsMay(integration()), juce::dontSendNotification);
}

bool SettingsForm::costsNow() const {
    const auto& m = installed_.manifest;
    const auto stored = IntegrationsStore::readerFor(m);
    return anythingCosts(m, stored);
}

SheetBanner::Mood SettingsForm::moodNow() const {
    const auto& m = installed_.manifest;
    if (!installed_.builtIn && !IntegrationSettings::isOn(m.id)) return SheetBanner::Mood::Off;
    if (!missingSettings(m, IntegrationsStore::readerFor(m)).empty() || fields_.needsPrograms()) return SheetBanner::Mood::Needs;
    if (const auto answers = fields_.answers()) return *answers ? SheetBanner::Mood::Ready : SheetBanner::Mood::Trouble;
    return installed_.builtIn ? SheetBanner::Mood::Unsaid : SheetBanner::Mood::On;
}

void SettingsForm::fit() {
    const bool costs = costsNow();
    aiClients_.setVisible(costs);
    aiClientsNote_.setVisible(costs);
    banner_.setMood(moodNow());
    int height = banner_.heightFor(kWidth) + kGap + (reason_.isVisible() ? heightOf(reason_) + kGap : 0);
    height += std::min(fields_.preferredHeight(), kTallestList);
    if (costs) height += kGap + kLineH + heightOf(aiClientsNote_);
    if (!buttons_.empty()) height += kGap + kButtonH;
    fields_.showStatusOn(status_);
    height += kGap / 2 + std::max(kStatusH, heightOf(status_)) + kGap / 2;
    setSize(kWidth, height);
    resized();
}

void SettingsForm::press(const ButtonSpec& button) {
    const auto title = juce::String(button.title);
    fields_.say(tr("settings.button-running", "{button}...", {{"button", title}}), false);
    fields_.calls().run(button.command, [this, title](const Outcome& o) {
        const auto said = juce::String(o.text).trim().substring(0, kLongestAnswer);
        fields_.say(o.ok ? said
                         : tr("settings.button-failed", "{button} did not finish: {reason}",
                              {{"button", title}, {"reason", juce::String(o.error)}}),
                    !o.ok);
    });
}

void SettingsForm::pressForTest(const std::string& button) {
    for (const auto& b : installed_.manifest.contributes.buttons)
        if (b.id == button) press(b);
}

int SettingsForm::topForTest(const std::string& key) const {
    const auto* side = fields_.sideForTest(key);
    return side != nullptr ? getLocalPoint(side, juce::Point<int>()).y : -1;
}

bool SettingsForm::showsAllForTest() const {
    if (!banner_.showsAllForTest()) return false;
    for (const auto* l : {&reason_, &aiClientsNote_, &status_})
        if (l->isVisible() && l->getText().isNotEmpty() && !showsAllOf(*l, kLineH, kMoreLineH)) return false;
    return true;
}

void SettingsForm::paint(juce::Graphics& g) { g.fillAll(Palette::background); }

void SettingsForm::resized() {
    auto r = getLocalBounds();
    banner_.setBounds(r.removeFromTop(banner_.heightFor(getWidth())));
    r = r.reduced(kMargin, 0);
    r.removeFromTop(kGap);
    if (reason_.isVisible()) {
        reason_.setBounds(r.removeFromTop(heightOf(reason_)));
        r.removeFromTop(kGap);
    }
    const int listH = fields_.preferredHeight();
    viewport_.setBounds(r.removeFromTop(std::min(listH, kTallestList)));
    fields_.setSize(viewport_.getWidth() - (listH > kTallestList ? viewport_.getScrollBarThickness() : 0), listH);
    if (aiClients_.isVisible()) {
        r.removeFromTop(kGap);
        aiClients_.setBounds(r.removeFromTop(kLineH));
        aiClientsNote_.setBounds(r.removeFromTop(heightOf(aiClientsNote_)));
    }
    if (!buttons_.empty()) {
        r.removeFromTop(kGap);
        auto row = r.removeFromTop(kButtonH);
        for (const auto& b : buttons_) {
            b->setBounds(row.removeFromLeft(b->bestWidth()));
            row.removeFromLeft(kGap);
        }
    }
    r.removeFromTop(kGap / 2);
    status_.setBounds(r.withTrimmedBottom(kGap / 2));
}

}

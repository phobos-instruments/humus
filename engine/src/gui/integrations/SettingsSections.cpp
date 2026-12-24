// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/SettingsSections.h"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "gui/common/Localisation.h"
#include "gui/integrations/CommandCalls.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/sheet/WrappedText.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr float kTitleFont = 13.0f;
constexpr float kSmallFont = 11.5f;
constexpr float kCorner = 6.0f;
constexpr int kTitleShare = 2;
constexpr int kLineH = 18;
constexpr int kMoreLineH = 14;

const SectionSpec* sectionOn(const std::string& page, const Manifest& m) {
    for (const auto& s : m.contributes.sections)
        if (s.page == page) return &s;
    return nullptr;
}

}

int SettingsSections::Section::statusHeight(int width) const {
    return std::max(kStatusH, wrappedHeight(*status, width, kLineH, kMoreLineH));
}

int SettingsSections::Section::height(int width) const {
    return kPad * 2 + kHeadH + fields->preferredHeight() + statusHeight(width);
}

SettingsSections::SettingsSections(CommandCalls* calls, IntegrationRuntime* runtime) : calls_(calls), runtime_(runtime) {
    if (calls_ != nullptr) news_ = calls_->settingsChanges();
    if (news_ != nullptr) news_->addChangeListener(this);
}

SettingsSections::~SettingsSections() {
    if (news_ != nullptr) news_->removeChangeListener(this);
}

std::vector<Installed> SettingsSections::contributors() const {
    std::vector<Installed> out;
    if (page_.empty()) return out;
    for (auto& i : IntegrationsStore::listed())
        if (i.usable() && IntegrationSettings::isOn(i.manifest.id) && sectionOn(page_, i.manifest) != nullptr) out.push_back(std::move(i));
    return out;
}

bool SettingsSections::sameAs(const std::vector<Installed>& wanted) const {
    if (wanted.size() != sections_.size()) return false;
    for (std::size_t i = 0; i < wanted.size(); ++i)
        if (wanted[i].manifest.id != sections_[i].integration || sectionOn(page_, wanted[i].manifest)->settings != sections_[i].keys) return false;
    return true;
}

void SettingsSections::showPage(std::string_view page) {
    page_ = std::string(page);
    build(contributors());
}

void SettingsSections::changeListenerCallback(juce::ChangeBroadcaster*) {
    const auto wanted = contributors();
    if (sameAs(wanted)) {
        for (const auto& s : sections_) s.fields->reread();
        return;
    }
    build(wanted);
}

void SettingsSections::build(const std::vector<Installed>& wanted) {
    sections_.clear();
    for (const auto& i : wanted) {
        const auto& m = i.manifest;
        const auto* spec = sectionOn(page_, m);
        Section s;
        s.integration = m.id;
        s.keys = spec->settings;
        s.title = std::make_unique<juce::Label>();
        s.title->setText(juce::String(spec->title), juce::dontSendNotification);
        s.title->setFont(juce::FontOptions(kTitleFont).withStyle("Bold"));
        s.title->setColour(juce::Label::textColourId, Palette::text);
        s.from = std::make_unique<juce::Label>();
        s.from->setText(tr("settings.section-from", "Added by {integration}", {{"integration", juce::String(m.name)}}), juce::dontSendNotification);
        s.from->setFont(juce::FontOptions(kSmallFont));
        s.from->setColour(juce::Label::textColourId, Palette::textDim);
        s.from->setJustificationType(juce::Justification::centredRight);
        s.fields = std::make_unique<SettingFieldList>(m, spec->settings, runtime_);
        s.fields->onSaved = [this, id = m.id](const std::string& key) {
            if (calls_ != nullptr) calls_->settingSaved(id, key);
        };
        s.fields->onAsked = [this] { if (news_ != nullptr) news_->sendChangeMessage(); };
        s.status = std::make_unique<juce::Label>();
        s.status->setFont(juce::FontOptions(kSmallFont));
        s.status->setMinimumHorizontalScale(1.0f);
        s.status->setJustificationType(juce::Justification::topLeft);
        s.fields->onChanged = [this] { told(); };
        addAndMakeVisible(*s.title);
        addAndMakeVisible(*s.from);
        addAndMakeVisible(*s.fields);
        addAndMakeVisible(*s.status);
        sections_.push_back(std::move(s));
    }
    told();
}

void SettingsSections::told() {
    for (const auto& s : sections_) s.fields->showStatusOn(*s.status);
    resized();
    repaint();
    if (onHeight) onHeight();
}

int SettingsSections::preferredHeight(int width) const {
    if (sections_.empty()) return 0;
    int h = kGap;
    for (const auto& s : sections_) h += s.height(innerWidth(width)) + kGap;
    return h;
}

juce::StringArray SettingsSections::titlesForTest() const {
    juce::StringArray out;
    for (const auto& s : sections_) out.add(s.title->getText() + " / " + s.from->getText());
    return out;
}

SettingFieldList* SettingsSections::fieldsForTest(const std::string& integration) const {
    for (const auto& s : sections_)
        if (s.integration == integration) return s.fields.get();
    return nullptr;
}

bool SettingsSections::showsAllForTest() const {
    return std::all_of(sections_.begin(), sections_.end(), [](const Section& s) { return showsAllOf(*s.status, kLineH, kMoreLineH); });
}

void SettingsSections::paint(juce::Graphics& g) {
    g.setColour(Palette::panel);
    for (const auto& s : sections_)
        g.fillRoundedRectangle(juce::Rectangle<int>(kMargin, s.top, getWidth() - kMargin * 2, s.height(innerWidth(getWidth()))).toFloat(), kCorner);
}

void SettingsSections::resized() {
    int y = kGap;
    for (auto& s : sections_) {
        s.top = y;
        auto r = juce::Rectangle<int>(kMargin, y, getWidth() - kMargin * 2, s.height(innerWidth(getWidth()))).reduced(kPad);
        auto head = r.removeFromTop(kHeadH);
        s.from->setBounds(head.removeFromRight(head.getWidth() / kTitleShare));
        s.title->setBounds(head);
        s.status->setBounds(r.removeFromBottom(s.statusHeight(innerWidth(getWidth()))));
        s.fields->setBounds(r);
        y += s.height(innerWidth(getWidth())) + kGap;
    }
}

}

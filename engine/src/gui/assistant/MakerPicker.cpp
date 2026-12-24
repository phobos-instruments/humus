// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/assistant/MakerPicker.h"

#include <algorithm>
#include <utility>

#include "core/integrations/ServiceRegistry.h"
#include "gui/common/Localisation.h"
#include "gui/host/AssistantHost.h"
#include "gui/integrations/CommandCalls.h"
#include "gui/integrations/IntegrationRuntime.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationTrust.h"
#include "gui/integrations/IntegrationsStore.h"
#include "gui/integrations/ModelDownloads.h"
#include "gui/integrations/ModelWords.h"
#include "gui/integrations/ReadinessText.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

using integrations::Maker;
using integrations::Readiness;
using integrations::Service;
namespace makers = integrations::makers;

constexpr int kGap = 8;
constexpr int kFixW = 120;
constexpr float kFont = 13.0f;
constexpr float kSmallFont = 12.0f;
constexpr int kIntegrationsItem = 1000000;
constexpr int kSettingsItem = kIntegrationsItem + 1;

juce::String builtInName() { return tr("sample-lab.built-in", "Built in"); }

juce::String choiceText(const Maker& m) {
    if (m.id.empty()) return tr("sample-lab.no-maker", "Nothing set up");
    return (m.builtIn ? builtInName() : juce::String(m.label())) + juce::String::fromUTF8(" \xe2\x96\xbe");
}

std::shared_ptr<const integrations::Provider> providerOf(Service service, const std::string& id) {
    for (const auto& p : integrations::ServiceRegistry::instance().all())
        if (p->info().integration == id && p->provides(service, integrations::Want::Any)) return p;
    return nullptr;
}

void style(juce::Label& l, float size, juce::Colour colour) {
    l.setFont(juce::FontOptions(size));
    l.setColour(juce::Label::textColourId, colour);
    l.setMinimumHorizontalScale(1.0f);
    l.setJustificationType(juce::Justification::centredLeft);
}

}

MakerPicker::MakerPicker(AssistantHost& host, Service service, const juce::String& label, int labelWidth)
    : host_(host), service_(service), labelWidth_(labelWidth), gear_(IconGlyph::Gear, tr("maker.gear-tip", "Settings")) {
    label_.setText(label, juce::dontSendNotification);
    style(label_, kFont, Palette::text);
    style(state_, kSmallFont, Palette::textDim);
    addAndMakeVisible(label_);
    addAndMakeVisible(choice_);
    addChildComponent(state_);
    addChildComponent(fix_);
    choice_.onClick = [this, safe = SafePointer<MakerPicker>(this)] {
        menu().showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&choice_),
                             [safe](int item) { if (safe != nullptr) safe->picked(item); });
    };
    fix_.onClick = [this] { fixIt(); };
    style(word_, kSmallFont, Palette::textDim);
    addChildComponent(word_);
    gear_.onClick = [this] { openSettings(); };
    addChildComponent(gear_);
    if (auto* calls = host_.commandCalls()) news_ = calls->settingsChanges();
    if (news_ != nullptr) news_->addChangeListener(this);
    if (auto* d = downloads()) {
        downloadNews_ = d->news();
        downloadNews_->addChangeListener(this);
        finished_ = d->finished();
    }
    look();
}

MakerPicker::~MakerPicker() {
    if (news_ != nullptr) news_->removeChangeListener(this);
    if (downloadNews_ != nullptr) downloadNews_->removeChangeListener(this);
}

integrations::ModelDownloads* MakerPicker::downloads() const {
    auto* runtime = host_.integrationRuntime();
    return runtime != nullptr ? &runtime->downloads() : nullptr;
}

void MakerPicker::changeListenerCallback(juce::ChangeBroadcaster* source) {
    if (source != downloadNews_.get()) return refresh();
    const int finished = downloads() != nullptr ? downloads()->finished() : finished_;
    if (std::exchange(finished_, finished) != finished) return refresh();
    showDownload();
}

bool MakerPicker::showDownload() {
    if (downloads() == nullptr || !maker_.offersDownload()) return false;
    ++checks_;
    const auto* o = maker_.chosenModel();
    const auto model = juce::String(o->title);
    const auto* d = downloads()->find(maker_.id, maker_.modelKey, maker_.model);
    if (d != nullptr && d->running) {
        const auto got = juce::String(juce::roundToInt(std::max(0.0, d->fraction) * 100.0)) + "%";
        say(tr("maker.downloading", "Downloading {model}: {done}", {{"model", model}, {"done", got}}), Fix::Stop, Standing::Blocked);
    } else if (d != nullptr && !d->problem.empty()) {
        say(tr("maker.did-not-download", "{model} did not download; its settings say why.", {{"model", model}}), Fix::SeeWhy, Standing::Blocked);
    } else if (o->bytes > 0.0) {
        say(tr("maker.not-here-size", "{model} is not on this computer yet: {size} to download.",
               {{"model", model}, {"size", integrations::downloadSize(o->bytes)}}),
            Fix::Download, Standing::Blocked);
    } else {
        say(tr("maker.not-here", "{model} is not on this computer yet.", {{"model", model}}), Fix::Download, Standing::Blocked);
    }
    return true;
}

juce::String MakerPicker::fixText(Fix fix) {
    switch (fix) {
        case Fix::SwitchOn: return tr("sample-lab.switch-on", "Switch on");
        case Fix::Settings:
        case Fix::SeeWhy: return tr("sample-lab.open-settings", "Settings...");
        case Fix::TryAgain: return tr("sample-lab.try-again", "Try again");
        case Fix::Download: return tr("model.download", "Download");
        case Fix::Stop: return tr("model.stop", "Stop");
        case Fix::Integrations: return tr("maker.integrations", "Integrations...");
        case Fix::ChooseModel: return tr("maker.choose", "Choose...");
        case Fix::None: break;
    }
    return {};
}

void MakerPicker::addItem(juce::PopupMenu& menu, const juce::String& text, Item item, bool ticked, bool enabled) {
    items_.push_back(std::move(item));
    menu.addItem((int) items_.size(), text, enabled, ticked);
}

void MakerPicker::addModels(juce::PopupMenu& menu, const Maker& m, bool chosen) {
    if (service_ == Service::TextToText && !m.modelKey.empty()) {
        if (!m.defaultModel.empty())
            addItem(menu, tr("maker.default-model", "Default model ({model})", {{"model", juce::String(m.defaultModel)}}),
                    {m.id, std::string()}, chosen && m.usesDefault);
        if (!m.usesDefault && m.chosenModel() == nullptr) addItem(menu, juce::String(m.model), {m.id, m.model}, chosen);
    } else if (m.models.empty()) {
        addItem(menu,
                m.builtIn ? tr("sample-lab.built-in-recipes", "Synth recipes written by your AI model")
                          : tr("sample-lab.default-model", "Its own default model"),
                {m.id, std::nullopt}, chosen);
    }
    const bool explicitly = service_ != Service::TextToText || !m.usesDefault;
    for (const auto& o : m.models)
        addItem(menu, integrations::optionWords(o), {m.id, o.value}, chosen && explicitly && o.value == m.model, o.runs);
}

juce::PopupMenu MakerPicker::menu() {
    juce::PopupMenu menu;
    items_.clear();
    const auto now = makers::chosen(service_);
    for (const auto& m : makers::all(service_)) {
        menu.addSectionHeader(m.builtIn ? builtInName()
                              : m.on    ? juce::String(m.name)
                                        : tr("sample-lab.maker-off", "{maker}, switched off", {{"maker", juce::String(m.name)}}));
        addModels(menu, m, m.id == now.id);
    }
    menu.addSeparator();
    if (!now.id.empty() && !now.builtIn && host_.commandCalls() != nullptr)
        menu.addItem(kSettingsItem, tr("maker.settings", "{maker} settings...", {{"maker", juce::String(now.name)}}));
    menu.addItem(kIntegrationsItem, fixText(Fix::Integrations), onOpenIntegrations != nullptr);
    return menu;
}

juce::StringArray MakerPicker::itemsForTest() {
    juce::StringArray out;
    const auto shown = menu();
    for (juce::PopupMenu::MenuItemIterator it(shown); it.next();) {
        const auto& item = it.getItem();
        if (item.isSectionHeader) out.add("# " + item.text);
        else if (!item.isSeparator) out.add(item.isTicked ? "* " + item.text : item.text);
    }
    return out;
}

void MakerPicker::picked(int item) {
    if (item == kIntegrationsItem) {
        if (onOpenIntegrations) onOpenIntegrations();
    } else if (item == kSettingsItem) {
        if (auto* calls = host_.commandCalls()) calls->openSettings(makers::chosen(service_).id, {});
    } else if (item > 0 && item <= (int) items_.size()) {
        const auto chosen = items_[(size_t) item - 1];
        pick(chosen.id, chosen.model);
    }
}

void MakerPicker::pick(const std::string& id, const std::optional<std::string>& model) {
    makers::choose(service_, id, model, host_.integrationRuntime());
    check();
    if (news_ != nullptr) news_->sendChangeMessage();
}

void MakerPicker::refreshLists() {
    if (auto* runtime = host_.integrationRuntime())
        makers::refresh(service_, *runtime, [safe = SafePointer<MakerPicker>(this)](const std::string& id) {
            if (safe != nullptr) safe->listedOne(id);
        });
}

void MakerPicker::listedOne(const std::string& id) {
    if (id != maker_.id) return;
    const bool offered = maker_.offersDownload();
    maker_ = makers::named(service_, id);
    if (showDownload()) return;
    if (offered) return check();
    if (onChanged) onChanged();
}

void MakerPicker::refresh() {
    refreshLists();
    check();
}

juce::String MakerPicker::aboutNeeded(const juce::String& text) const {
    if (needed_.id == maker_.id) return text;
    return tr("maker.needed-state", "{maker}: {state}", {{"maker", juce::String(needed_.name)}, {"state", text}});
}

void MakerPicker::look() {
    ++checks_;
    maker_ = makers::chosen(service_);
    needed_ = makers::behind(service_, maker_);
    choice_.setButtonText(choiceText(maker_));
    if (maker_.id.empty())
        return say(service_ == Service::TextToText ? tr("maker.nothing-answers", "Nothing is set up to answer.")
                                                   : tr("sample-lab.nothing-set-up", "Nothing is set up to make sound."),
                   Fix::Integrations, Standing::Blocked);
    if (needed_.id.empty())
        return say(tr("maker.nothing-writes-recipes", "Nothing is set up to write its recipes."), Fix::Integrations, Standing::Blocked);
    if (!needed_.on)
        return say(tr("sample-lab.switched-off", "{maker} is switched off.", {{"maker", juce::String(needed_.name)}}), Fix::SwitchOn,
                   Standing::Blocked);
    if (service_ == Service::TextToText && !maker_.chats)
        return say(tr("maker.cannot-change-a-patch", "{maker} writes presets and Sample Lab recipes, but cannot change a patch.",
                      {{"maker", juce::String(maker_.name)}}),
                   Fix::None, Standing::Blocked);
    if (service_ == Service::TextToText && !maker_.modelKey.empty() && maker_.model.empty())
        return say(tr("maker.choose-model", "Choose a model to answer."), Fix::ChooseModel, Standing::Blocked);
    if (showDownload()) return;
    say({}, Fix::None, Standing::Unknown);
}

void MakerPicker::check() {
    look();
    if (standing_ == Standing::Blocked) return;
    const auto provider = providerOf(service_, maker_.id);
    if (provider == nullptr) return;
    say(tr("sample-lab.checking", "Checking {maker}...", {{"maker", juce::String(needed_.name)}}), Fix::None, Standing::Unknown);
    provider->check(service_, [safe = SafePointer<MakerPicker>(this), ticket = checks_](integrations::State state) {
        juce::MessageManager::callAsync([safe, ticket, state = std::move(state)] {
            if (safe != nullptr && safe->checks_ == ticket) safe->arrived(state);
        });
    });
}

void MakerPicker::arrived(const integrations::State& state) {
    if (state.readiness == Readiness::Ready) return say({}, Fix::None, Standing::Ready);
    const bool blocked = state.readiness == Readiness::NeedsKey || state.readiness == Readiness::Off;
    say(aboutNeeded(integrations::stateInWords(state)), state.readiness == Readiness::NotAnswering ? Fix::TryAgain : Fix::Settings,
        blocked ? Standing::Blocked : Standing::Trouble);
}

void MakerPicker::say(const juce::String& text, Fix fix, Standing standing) {
    standing_ = standing;
    state_.setText(text, juce::dontSendNotification);
    state_.setTooltip(text);
    state_.setVisible(text.isNotEmpty() && (!header_ || banner()));
    word_.setText(standing == Standing::Ready ? tr("integrations.ready", "Ready") : standing == Standing::Unknown ? text : juce::String(),
                  juce::dontSendNotification);
    word_.setVisible(header_ && word_.getText().isNotEmpty());
    fixKind_ = fix;
    fix_.setButtonText(fixText(fix));
    fix_.setVisible(fix != Fix::None);
    resized();
    if (onChanged) onChanged();
}

void MakerPicker::fixIt() {
    switch (fixKind_) {
        case Fix::SwitchOn: {
            integrations::Installed installed;
            if (!integrations::IntegrationsStore::installed(needed_.id, installed)) return;
            if (const auto why = integrations::IntegrationTrust::switchingOn(installed); !why.empty())
                return say(juce::String(why), Fix::Settings, Standing::Blocked);
            integrations::IntegrationSettings::setOn(needed_.id, true);
            if (auto* calls = host_.commandCalls()) calls->switched(needed_.id, true);
            else integrations::IntegrationsStore::load();
            refresh();
            break;
        }
        case Fix::Settings:
            if (auto* calls = host_.commandCalls()) calls->openSettings(needed_.id, state_.getText());
            break;
        case Fix::TryAgain: refresh(); break;
        case Fix::SeeWhy:
            if (auto* calls = host_.commandCalls()) calls->openSettings(maker_.id, {});
            break;
        case Fix::Download: downloads()->start(maker_.id, maker_.modelKey, maker_.downloadCommand, maker_.model); break;
        case Fix::Stop: downloads()->stop(maker_.id, maker_.modelKey, maker_.model); break;
        case Fix::Integrations:
            if (onOpenIntegrations) onOpenIntegrations();
            break;
        case Fix::ChooseModel:
            if (choice_.onClick) choice_.onClick();
            break;
        case Fix::None: break;
    }
}

void MakerPicker::useHeaderLook() {
    header_ = true;
    style(label_, kSmallFont, Palette::textDim);
    gear_.setVisible(true);
    look();
}

bool MakerPicker::banner() const {
    return (standing_ == Standing::Trouble || standing_ == Standing::Blocked) && state_.getText().isNotEmpty();
}

int MakerPicker::preferredHeight() const {
    if (header_) return kHeaderH + (banner() ? kStateH + kGap / 2 : 0);
    return kRowH + (state_.getText().isEmpty() ? 0 : kStateH);
}

juce::Colour MakerPicker::dotColour() const {
    switch (standing_) {
        case Standing::Ready: return Palette::accent;
        case Standing::Trouble:
        case Standing::Blocked: return Palette::warnAmber();
        case Standing::Unknown: break;
    }
    return Palette::textDim;
}

void MakerPicker::openSettings() {
    auto* calls = host_.commandCalls();
    if (calls != nullptr && !needed_.id.empty()) calls->openSettings(needed_.id, {});
    else if (onOpenIntegrations) onOpenIntegrations();
}

void MakerPicker::paint(juce::Graphics& g) {
    if (!header_) return;
    const auto row = getLocalBounds().removeFromTop(kHeaderH);
    g.setColour(dotColour());
    g.fillEllipse((float) kGap / 2, (float) row.getCentreY() - kDot / 2.0f, (float) kDot, (float) kDot);
    if (!banner()) return;
    const auto band = getLocalBounds().withTrimmedTop(kHeaderH).toFloat().reduced(0.5f);
    g.setColour(Palette::warnAmber().withAlpha(alpha::scrim));
    g.fillRoundedRectangle(band, SheetButton::kCorner);
    g.setColour(Palette::warnAmber().withAlpha(alpha::dim));
    g.drawRoundedRectangle(band, SheetButton::kCorner, 1.0f);
}

void MakerPicker::resizeHeader() {
    auto r = getLocalBounds();
    auto row = r.removeFromTop(kHeaderH);
    row.removeFromLeft(kGap / 2 + kDot + kGap);
    label_.setBounds(row.removeFromLeft(juce::roundToInt(juce::GlyphArrangement::getStringWidth(label_.getFont(), label_.getText())) + label_.getBorderSize().getLeftAndRight() + 2));
    gear_.setBounds(row.removeFromRight(kGearW).withSizeKeepingCentre(kGearW, kGearW));
    row.removeFromRight(kGap / 2);
    const int chosen = std::min(row.getWidth() * 2 / 3, choice_.bestWidth());
    choice_.setBounds(row.removeFromLeft(chosen).withSizeKeepingCentre(chosen, kRowH));
    row.removeFromLeft(kGap);
    word_.setBounds(row);
    if (!banner()) return;
    auto band = r.withTrimmedTop(kGap / 2).reduced(kGap, 0);
    if (fix_.isVisible()) fix_.setBounds(band.removeFromRight(std::min(fix_.bestWidth(), band.getWidth() / 2)).withSizeKeepingCentre(fix_.bestWidth(), kRowH - 4));
    state_.setBounds(band.withTrimmedRight(kGap));
}

void MakerPicker::resized() {
    if (header_) return resizeHeader();
    auto r = getLocalBounds();
    auto row = r.removeFromTop(kRowH);
    label_.setBounds(row.removeFromLeft(labelWidth_));
    choice_.setBounds(row);
    auto line = r.removeFromTop(kStateH);
    line.removeFromLeft(labelWidth_);
    if (fix_.isVisible()) fix_.setBounds(line.removeFromRight(std::min(kFixW, line.getWidth() / 2)).withSizeKeepingCentre(kFixW, kRowH));
    state_.setBounds(line.reduced(0, kGap / 4));
}

}

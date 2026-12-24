// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/ServiceAnswers.h"

#include <algorithm>

#include "core/integrations/ServiceRegistry.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/ReadinessText.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr int kRowH = 28;
constexpr int kStateH = 34;
constexpr int kChoiceW = 150;
constexpr int kTestW = 56;
constexpr int kGap = 8;
constexpr int kLabelW = 250;
constexpr float kSmallFont = 11.5f;

juce::String serviceTitle(Service service) {
    switch (service) {
        case Service::Get: return tr("integrations.answers-get", "Getting sound and video from links");
        case Service::Hear: return tr("integrations.answers-hear", "Hearing tempo and key");
        case Service::TextToText: return tr("integrations.answers-text-to-text", "Writing text");
        case Service::TextToSound: return tr("integrations.answers-text-to-sound", "Making sound from words");
    }
    return {};
}

Want wantFor(Service service) { return service == Service::Get ? Want::Sound : Want::Any; }

std::vector<ServiceRegistry::ProviderPtr> choicesFor(Service service) {
    auto& registry = ServiceRegistry::instance();
    if (service != Service::Get) return registry.providersOf(service, Want::Any);
    auto out = registry.providersOf(Service::Get, Want::Sound);
    for (const auto& p : registry.providersOf(Service::Get, Want::Video))
        if (std::find(out.begin(), out.end(), p) == out.end()) out.push_back(p);
    return out;
}

}

void ServiceAnswers::rebuild() {
    rows_.clear();
    for (const auto service : services_) {
        const auto choices = choicesFor(service);
        const bool pair = isPair(service);
        if (choices.size() < 2) continue;
        auto row = std::make_unique<Row>();
        row->service = service;
        row->label.setText(tr("integrations.answered-by", "{service} is answered by", {{"service", serviceTitle(service)}}),
                           juce::dontSendNotification);
        row->label.setColour(juce::Label::textColourId, Palette::text);
        row->label.setFont(juce::FontOptions(kSmallFont));
        addAndMakeVisible(row->label);
        const auto active = ServiceRegistry::instance().active(service, wantFor(service));
        for (const auto& p : choices) {
            const auto info = p->info();
            row->ids.push_back(info.integration);
            const int itemId = (int) row->ids.size();
            row->choice.addItem(info.builtIn ? tr("integrations.built-in", "Built in") : juce::String(info.name), itemId);
            if (p == active) {
                row->choice.setSelectedId(itemId, juce::dontSendNotification);
                row->active = info.integration;
            }
        }
        row->choice.onChange = [this, r = row.get()] {
            const int picked = r->choice.getSelectedId() - 1;
            if (picked < 0 || picked >= (int) r->ids.size()) return;
            IntegrationSettings::setAnsweredBy(r->service, r->ids[(size_t) picked]);
            if (onChosen) onChosen();
        };
        addAndMakeVisible(row->choice);
        if (pair) {
            row->state.setFont(juce::FontOptions(kSmallFont));
            row->state.setMinimumHorizontalScale(1.0f);
            row->state.setJustificationType(juce::Justification::topLeft);
            row->state.setBorderSize({0, 0, 0, 0});
            addAndMakeVisible(row->state);
            row->test.setButtonText(tr("integrations.test-service", "Test"));
            row->test.setEnabled(!row->active.empty());
            row->test.onClick = [this, r = row.get()] {
                checked_.erase(r->service);
                check(*r);
            };
            addAndMakeVisible(row->test);
            if (row->active.empty()) show(*row, {Readiness::Off, tr("integrations.state-nothing", "nothing installed answers this yet").toStdString()});
            else if (const auto it = checked_.find(service); it != checked_.end() && it->second.first == row->active) show(*row, it->second.second);
            else if (const auto at = checking_.find(service); at != checking_.end() && at->second == row->active) showChecking(*row);
        }
        rows_.push_back(std::move(row));
    }
    resized();
    checkUnseen();
}

void ServiceAnswers::checkUnseen() {
    if (!isShowing()) return;
    for (auto& row : rows_) {
        if (!isPair(row->service) || row->active.empty()) continue;
        const auto done = checked_.find(row->service);
        if (done != checked_.end() && done->second.first == row->active) continue;
        const auto running = checking_.find(row->service);
        if (running != checking_.end() && running->second == row->active) continue;
        check(*row);
    }
}

void ServiceAnswers::check(Row& row) {
    const auto provider = ServiceRegistry::instance().active(row.service, wantFor(row.service));
    if (provider == nullptr) return;
    showChecking(row);
    const auto service = row.service;
    const auto id = provider->info().integration;
    checking_[service] = id;
    provider->check(service, [safe = SafePointer<ServiceAnswers>(this), service, id](State state) {
        juce::MessageManager::callAsync([safe, service, id, state = std::move(state)] {
            if (safe != nullptr) safe->arrived(service, id, state);
        });
    });
}

void ServiceAnswers::showChecking(Row& row) {
    row.state.setColour(juce::Label::textColourId, Palette::textDim);
    row.state.setText(tr("integrations.state-checking", "Checking..."), juce::dontSendNotification);
}

void ServiceAnswers::arrived(Service service, const std::string& id, const State& state) {
    checked_[service] = {id, state};
    if (const auto it = checking_.find(service); it != checking_.end() && it->second == id) checking_.erase(it);
    if (auto* row = rowFor(service); row != nullptr && row->active == id) show(*row, state);
}

void ServiceAnswers::show(Row& row, const State& state) {
    const auto line = stateInWords(state);
    row.state.setText(line, juce::dontSendNotification);
    row.state.setTooltip(line);
    row.state.setColour(juce::Label::textColourId,
                        state.readiness == Readiness::Ready ? Palette::textDim : Palette::warnAmber());
}

ServiceAnswers::Row* ServiceAnswers::rowFor(Service service) const {
    for (const auto& r : rows_)
        if (r->service == service) return r.get();
    return nullptr;
}

int ServiceAnswers::preferredHeight() const {
    int h = 0;
    for (const auto& row : rows_) h += kRowH + (isPair(row->service) ? kStateH : 0);
    return h;
}

int ServiceAnswers::choicesForTest(Service service) const {
    const auto* row = rowFor(service);
    return row == nullptr ? 0 : row->choice.getNumItems();
}

juce::String ServiceAnswers::stateForTest(Service service) const {
    const auto* row = rowFor(service);
    return row == nullptr ? juce::String() : row->state.getText();
}

juce::Button* ServiceAnswers::testButtonForTest(Service service) {
    auto* row = rowFor(service);
    return row == nullptr || !isPair(service) ? nullptr : &row->test;
}

void ServiceAnswers::resized() {
    auto r = getLocalBounds();
    for (auto& row : rows_) {
        auto line = r.removeFromTop(kRowH).reduced(0, 2);
        row->choice.setBounds(line.removeFromRight(kChoiceW));
        if (isPair(row->service)) {
            line.removeFromRight(kGap);
            row->test.setBounds(line.removeFromRight(kTestW));
        }
        line.removeFromRight(kGap);
        row->label.setBounds(line.removeFromLeft(std::min(kLabelW, line.getWidth())));
        if (isPair(row->service)) row->state.setBounds(r.removeFromTop(kStateH).withTrimmedBottom(kGap));
    }
}

}

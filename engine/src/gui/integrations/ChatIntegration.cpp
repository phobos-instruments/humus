// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/ChatIntegration.h"

#include <vector>

#include "gui/integrations/IntegrationRuntime.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/ReadinessText.h"

namespace hum::integrations {

void ChatIntegration::addTo(IntegrationRuntime& runtime) {
    static std::vector<std::unique_ptr<ChatIntegration>> all = [] {
        std::vector<std::unique_ptr<ChatIntegration>> made;
        for (const auto& p : chatProviders()) made.push_back(std::make_unique<ChatIntegration>(p));
        return made;
    }();
    for (const auto& one : all) runtime.addBuiltIn(one->provider_->info().integration, *one);
}

juce::String ChatIntegration::status() const { return readinessWord(working() ? Readiness::Ready : Readiness::Off); }

bool ChatIntegration::working() const { return IntegrationSettings::isOn(provider_->info().integration); }

bool ChatIntegration::check(StateDone done) const {
    if (!working()) return false;
    provider_->check(Service::TextToText, std::move(done));
    return true;
}

void ChatIntegration::run(const std::string& command, Session::Done done) {
    if (command != kListModels) {
        BuiltIn::run(command, std::move(done));
        return;
    }
    provider_->listModels([done = std::move(done)](ModelList list) {
        Outcome o;
        o.ok = !list.models.empty() || list.state.readiness == Readiness::Ready || list.state.readiness == Readiness::NoModel;
        if (!o.ok) o.error = list.state.detail.empty() ? stateInWords(list.state).toStdString() : list.state.detail;
        json::Value::Items options;
        for (const auto& m : list.models)
            options.push_back(json::Value::fromMembers({{"value", json::Value::fromString(m.value)},
                                                        {"title", json::Value::fromString(m.title)},
                                                        {"in_memory", json::Value::fromBool(m.inMemory)}}));
        o.structured = json::Value::fromMembers({{"options", json::Value::fromItems(std::move(options))}});
        if (done) done(std::move(o));
    });
}

}

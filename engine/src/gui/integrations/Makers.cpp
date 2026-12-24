// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/Makers.h"

#include <algorithm>
#include <utility>

#include <juce_events/juce_events.h>

#include "core/integrations/Contributes.h"
#include "core/integrations/ServiceRegistry.h"
#include "core/integrations/Session.h"
#include "core/integrations/SettingValues.h"
#include "gui/integrations/ChatProvider.h"
#include "gui/integrations/IntegrationRuntime.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationsStore.h"

namespace hum::integrations {

namespace {

Maker makerFor(Service service, const Provider& provider) {
    const auto info = provider.info();
    Maker m;
    m.id = info.integration;
    m.name = info.name;
    m.builtIn = info.builtIn;
    m.on = info.builtIn || ServiceRegistry::instance().isOn(info.integration);
    m.chats = dynamic_cast<const ChatProvider*>(&provider) != nullptr;
    Installed installed;
    if (info.builtIn || !IntegrationsStore::installed(info.integration, installed)) return m;
    const auto stored = IntegrationsStore::readerFor(installed.manifest);
    std::string key;
    for (const auto& offer : installed.manifest.toolOffers) {
        if (offer.service != service) continue;
        key = offer.model;
        m.costs = offerCosts(offer, installed.manifest.settings, stored);
    }
    const auto* spec = installed.manifest.setting(key);
    if (spec == nullptr) return m;
    if (!settingShown(*spec, installed.manifest.settings, stored)) return m;
    m.modelKey = key;
    m.listCommand = spec->optionsFrom;
    m.downloadCommand = spec->download;
    m.models = spec->optionsFrom.empty() ? spec->options : described(*spec, IntegrationSettings::cachedOptions(m.id, key));
    m.model = settingText(*spec, stored(*spec));
    m.defaultModel = settingText(*spec, {});
    m.usesDefault = stored(*spec).empty();
    return m;
}

}

const Option* Maker::chosenModel() const {
    for (const auto& o : models)
        if (o.value == model) return &o;
    return nullptr;
}

bool Maker::needsFirstDownload() const {
    const auto* o = chosenModel();
    return o != nullptr && o->downloaded == Downloaded::No;
}

bool Maker::offersDownload() const {
    const auto* o = chosenModel();
    return on && needsFirstDownload() && !downloadCommand.empty() && o->runs && o->canDownload;
}

std::string Maker::label() const { return model.empty() ? name : name + ": " + model; }

namespace makers {

std::vector<Maker> all(Service service) {
    std::vector<Maker> out;
    for (const auto& p : ServiceRegistry::instance().all())
        if (p->provides(service, Want::Any)) out.push_back(makerFor(service, *p));
    std::stable_partition(out.begin(), out.end(), [](const Maker& m) { return m.builtIn; });
    return out;
}

Maker named(Service service, const std::string& id) {
    for (auto& m : all(service))
        if (m.id == id) return m;
    return {};
}

Maker chosen(Service service) {
    const auto id = ServiceRegistry::instance().chosen(service);
    if (!id.empty())
        if (auto m = named(service, id); !m.id.empty()) return m;
    const auto active = ServiceRegistry::instance().active(service, Want::Any);
    return active == nullptr ? Maker{} : makerFor(service, *active);
}

Maker behind(Service service, const Maker& maker) {
    return service == Service::TextToSound && maker.builtIn ? chosen(Service::TextToText) : maker;
}

void choose(Service service, const std::string& id, const std::optional<std::string>& model, IntegrationRuntime* runtime) {
    IntegrationSettings::setAnsweredBy(service, id);
    ServiceRegistry::instance().choose(service, id);
    const auto maker = named(service, id);
    if (maker.modelKey.empty() || !model.has_value()) return;
    if (*model == (maker.usesDefault ? std::string() : maker.model)) return;
    IntegrationSettings::setValue(id, maker.modelKey, *model);
    if (runtime != nullptr) runtime->settingsChanged(id);
}

void listed(Service service, const std::string& id, const std::vector<Option>& models) {
    const auto maker = named(service, id);
    if (!maker.modelKey.empty()) IntegrationSettings::cacheOptions(id, maker.modelKey, models);
}

void refresh(Service service, IntegrationRuntime& runtime, std::function<void(const std::string& id)> listedOne) {
    for (const auto& m : all(service)) {
        if (!m.on || m.builtIn || m.listCommand.empty()) continue;
        runtime.run(m.id, m.listCommand, json::Value::fromMembers({}),
                    json::Value::fromMembers({{"on", json::Value::fromString(kOnSettings)}}), nullptr,
                    [service, id = m.id, listedOne](Outcome o) {
                        if (!o.ok) return;
                        auto models = optionsFromAnswer(o.structured, o.text);
                        juce::MessageManager::callAsync([service, id, listedOne, models = std::move(models)] {
                            listed(service, id, models);
                            if (listedOne) listedOne(id);
                        });
                    });
    }
}

}

}

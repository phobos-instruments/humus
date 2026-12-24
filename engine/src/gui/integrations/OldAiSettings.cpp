// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/OldAiSettings.h"

#include <set>
#include <string>

#include <juce_core/juce_core.h>

#include "core/integrations/ServiceRegistry.h"
#include "gui/app/AppSettings.h"
#include "gui/integrations/ChatProvider.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationsStore.h"
#include "gui/integrations/ModelServerChat.h"

namespace hum::integrations {

namespace {

constexpr const char* kOldProvider = "ai.provider";
constexpr const char* kOldEndpoint = "ai.endpoint";
constexpr const char* kOldModel = "ai.model";
constexpr const char* kOldLocal = "ollama";
constexpr const char* kOldWriter = "humus-text";

std::string oldSetting(const char* key) { return AppSettings::instance().getString(key).trim().toStdString(); }

}

void carryOverOldAiSettings() {
    auto& settings = AppSettings::instance();
    if (settings.getInt(kOldAiCarried, 0) != 0) return;
    settings.set(kOldAiCarried, 1);
    IntegrationSettings::setOn(ModelServerChat::kId, true);
    if (const auto by = IntegrationSettings::answeredBy(Service::TextToText); by.empty() || by == kOldWriter)
        IntegrationSettings::setAnsweredBy(Service::TextToText, ModelServerChat::kId);
    if (const auto endpoint = oldSetting(kOldEndpoint); !endpoint.empty())
        IntegrationSettings::setValue(ModelServerChat::kId, ModelServerChat::kAddressKey, endpoint);
    const auto provider = oldSetting(kOldProvider);
    if (const auto model = oldSetting(kOldModel); !model.empty() && (provider.empty() || provider == kOldLocal))
        IntegrationSettings::setValue(ModelServerChat::kId, ModelServerChat::kModelKey, model);
}

void answerWithoutCarryingOver() {
    const bool carried = AppSettings::instance().getInt(kOldAiCarried, 0) != 0;
    registerChats(carried ? IntegrationSettings::switchedOn() : std::set<std::string>{ModelServerChat::kId});
    ServiceRegistry::instance().choose(Service::TextToText,
                                       carried ? IntegrationSettings::answeredBy(Service::TextToText) : ModelServerChat::kId);
}

}

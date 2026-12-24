// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "core/integrations/Services.h"
#include "core/integrations/SettingFields.h"

namespace hum::integrations {

class IntegrationRuntime;

struct Maker {
    std::string id;
    std::string name;
    bool builtIn = false;
    bool on = true;
    bool chats = false;
    bool costs = false;
    std::string modelKey;
    std::string listCommand;
    std::string downloadCommand;
    std::vector<Option> models;
    std::string model;
    std::string defaultModel;
    bool usesDefault = false;

    const Option* chosenModel() const;
    bool needsFirstDownload() const;
    bool offersDownload() const;
    std::string label() const;
};

namespace makers {

std::vector<Maker> all(Service service);
Maker named(Service service, const std::string& id);
Maker chosen(Service service);
Maker behind(Service service, const Maker& maker);
void choose(Service service, const std::string& id, const std::optional<std::string>& model, IntegrationRuntime* runtime);
void listed(Service service, const std::string& id, const std::vector<Option>& models);
void refresh(Service service, IntegrationRuntime& runtime, std::function<void(const std::string& id)> listedOne);

}

}

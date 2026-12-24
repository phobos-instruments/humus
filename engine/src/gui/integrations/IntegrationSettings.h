// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <set>
#include <string>
#include <vector>

#include "core/integrations/Services.h"
#include "core/integrations/SettingFields.h"

namespace hum::integrations {

struct IntegrationSettings {
    static std::set<std::string> switchedOn();
    static bool isOn(const std::string& id);
    static void setOn(const std::string& id, bool on);
    static std::string value(const std::string& id, const std::string& key);
    static void setValue(const std::string& id, const std::string& key, const std::string& value);
    static std::vector<Option> cachedOptions(const std::string& id, const std::string& key);
    static void cacheOptions(const std::string& id, const std::string& key, const std::vector<Option>& options);
    static bool aiClientsMay(const std::string& id);
    static void letAiClients(const std::string& id, bool may);
    static bool grants(const std::string& id, const std::string& permission);
    static void grant(const std::string& id, const std::vector<std::string>& asked, const std::string& permission, bool allowed);
    static void grantNothingNew(const std::string& id, const std::vector<std::string>& askedBefore);
    static void forgetGrants(const std::string& id);
    static std::string answeredBy(Service service);
    static void setAnsweredBy(Service service, const std::string& id);
};

}

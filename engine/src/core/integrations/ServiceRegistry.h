// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "core/integrations/Provider.h"

namespace hum::integrations {

class ServiceRegistry {
public:
    using ProviderPtr = std::shared_ptr<const Provider>;

    static ServiceRegistry& instance();

    void add(ProviderPtr provider);
    void removeIntegration(const std::string& integration);
    void setOn(const std::string& integration, bool on);
    bool isOn(const std::string& integration) const;
    void choose(Service service, const std::string& integration);
    std::string chosen(Service service) const;

    std::vector<ProviderPtr> providersOf(Service service, Want want) const;
    ProviderPtr active(Service service, Want want) const;
    ProviderPtr answering(Service service) const;
    ProviderPtr builtIn(Service service, Want want) const;
    StopAsk ask(const Ask& ask, AskProgress progress, AskDone done) const;
    bool has(Service service, Want want) const { return active(service, want) != nullptr; }
    bool offered(Service service) const;
    std::vector<ProviderPtr> all() const;
    void clear();

private:
    bool onLocked(const Provider& p) const;

    mutable std::mutex lock_;
    std::vector<ProviderPtr> providers_;
    std::set<std::string> off_;
    std::map<Service, std::string> chosen_;
};

}

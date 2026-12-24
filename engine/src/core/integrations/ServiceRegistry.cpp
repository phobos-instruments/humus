// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/ServiceRegistry.h"

#include <algorithm>
#include <utility>

namespace hum::integrations {

ServiceRegistry& ServiceRegistry::instance() {
    static ServiceRegistry registry;
    return registry;
}

void ServiceRegistry::add(ProviderPtr provider) {
    if (provider == nullptr) return;
    const std::lock_guard<std::mutex> g(lock_);
    const auto id = provider->info().integration;
    providers_.erase(std::remove_if(providers_.begin(), providers_.end(),
                                    [&](const ProviderPtr& p) { return p->info().integration == id; }),
                     providers_.end());
    providers_.push_back(std::move(provider));
}

void ServiceRegistry::removeIntegration(const std::string& integration) {
    const std::lock_guard<std::mutex> g(lock_);
    providers_.erase(std::remove_if(providers_.begin(), providers_.end(),
                                    [&](const ProviderPtr& p) { return p->info().integration == integration; }),
                     providers_.end());
}

void ServiceRegistry::setOn(const std::string& integration, bool on) {
    const std::lock_guard<std::mutex> g(lock_);
    if (on) off_.erase(integration);
    else off_.insert(integration);
}

bool ServiceRegistry::isOn(const std::string& integration) const {
    const std::lock_guard<std::mutex> g(lock_);
    return off_.count(integration) == 0;
}

void ServiceRegistry::choose(Service service, const std::string& integration) {
    const std::lock_guard<std::mutex> g(lock_);
    if (integration.empty()) chosen_.erase(service);
    else chosen_[service] = integration;
}

std::string ServiceRegistry::chosen(Service service) const {
    const std::lock_guard<std::mutex> g(lock_);
    const auto it = chosen_.find(service);
    return it == chosen_.end() ? std::string() : it->second;
}

bool ServiceRegistry::onLocked(const Provider& p) const {
    const auto info = p.info();
    return info.builtIn || off_.count(info.integration) == 0;
}

std::vector<ServiceRegistry::ProviderPtr> ServiceRegistry::providersOf(Service service, Want want) const {
    const std::lock_guard<std::mutex> g(lock_);
    std::vector<ProviderPtr> out;
    for (const auto& p : providers_)
        if (onLocked(*p) && p->provides(service, want)) out.push_back(p);
    return out;
}

ServiceRegistry::ProviderPtr ServiceRegistry::active(Service service, Want want) const {
    const auto offered = providersOf(service, want);
    if (offered.empty()) return nullptr;
    const auto choice = chosen(service);
    for (const auto& p : offered)
        if (!choice.empty() && p->info().integration == choice) return p;
    for (const auto& p : offered)
        if (p->info().builtIn) return p;
    return offered.front();
}

ServiceRegistry::ProviderPtr ServiceRegistry::answering(Service service) const {
    const auto choice = chosen(service);
    for (const auto& p : all())
        if (!choice.empty() && p->info().integration == choice && p->provides(service, Want::Any))
            return p->info().builtIn || isOn(choice) ? p : nullptr;
    return active(service, Want::Any);
}

bool ServiceRegistry::offered(Service service) const {
    const auto standsAlone = [this](Service needed) {
        const auto all = providersOf(needed, Want::Any);
        return std::any_of(all.begin(), all.end(), [](const ProviderPtr& p) { return p->leansOn().empty(); });
    };
    const auto all = providersOf(service, Want::Any);
    return std::any_of(all.begin(), all.end(), [&standsAlone](const ProviderPtr& p) {
        const auto needs = p->leansOn();
        return std::all_of(needs.begin(), needs.end(), standsAlone);
    });
}

ServiceRegistry::ProviderPtr ServiceRegistry::builtIn(Service service, Want want) const {
    for (const auto& p : providersOf(service, want))
        if (p->info().builtIn) return p;
    return nullptr;
}

std::vector<ServiceRegistry::ProviderPtr> ServiceRegistry::all() const {
    const std::lock_guard<std::mutex> g(lock_);
    return providers_;
}

void ServiceRegistry::clear() {
    const std::lock_guard<std::mutex> g(lock_);
    providers_.clear();
    off_.clear();
    chosen_.clear();
}

StopAsk ServiceRegistry::ask(const Ask& ask, AskProgress progress, AskDone done) const {
    const auto provider = answering(ask.service);
    if (provider == nullptr) {
        if (done) done(failedAnswer(Failure::NotOffered));
        return {};
    }
    return provider->ask(foldUndeclared(ask, provider->hints(ask.service)), std::move(progress), std::move(done));
}

}

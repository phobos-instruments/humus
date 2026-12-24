// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/SettingCalls.h"

#include <algorithm>
#include <cstdint>
#include <utility>

#include "core/integrations/Contributes.h"
#include "core/json/Json.h"
#include "gui/integrations/IntegrationRuntime.h"

namespace hum::integrations {

SettingCalls::SettingCalls(std::string integration, IntegrationRuntime* runtime)
    : integration_(std::move(integration)), runtime_(runtime) {}

SettingCalls::~SettingCalls() {
    const auto calls = *running_;
    running_.reset();
    if (runtime_ != nullptr)
        for (const auto call : calls) runtime_->cancel(call);
}

void SettingCalls::run(const std::string& command, Done done) {
    if (runtime_ == nullptr) return;
    struct Pending {
        std::int64_t call = 0;
        bool finished = false;
    };
    auto pending = std::make_shared<Pending>();
    auto target = json::Value::fromMembers({{"on", json::Value::fromString(kOnSettings)}});
    const std::weak_ptr<std::vector<std::int64_t>> running = running_;
    const auto id = runtime_->run(integration_, command, json::Value::fromMembers({}), std::move(target), nullptr,
                                  [running, pending, done = std::move(done)](Outcome o) {
                                      pending->finished = true;
                                      const auto calls = running.lock();
                                      if (calls == nullptr) return;
                                      calls->erase(std::remove(calls->begin(), calls->end(), pending->call), calls->end());
                                      done(o);
                                  });
    pending->call = id;
    if (pending->finished) return;
    if (const auto calls = running.lock()) calls->push_back(id);
}

}

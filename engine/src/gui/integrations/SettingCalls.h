// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "core/integrations/Session.h"

namespace hum::integrations {

class IntegrationRuntime;

class SettingCalls {
public:
    using Done = std::function<void(const Outcome&)>;

    SettingCalls(std::string integration, IntegrationRuntime* runtime);
    ~SettingCalls();
    SettingCalls(const SettingCalls&) = delete;
    SettingCalls& operator=(const SettingCalls&) = delete;

    bool canRun() const { return runtime_ != nullptr; }
    void run(const std::string& command, Done done);
    int pending() const { return (int) running_->size(); }

private:
    std::string integration_;
    IntegrationRuntime* runtime_;
    std::shared_ptr<std::vector<std::int64_t>> running_ = std::make_shared<std::vector<std::int64_t>>();
};

}

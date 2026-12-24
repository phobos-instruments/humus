// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include "core/integrations/ToolCalls.h"
#include "gui/host/EngineHost.h"
#include "gui/integrations/ChatIntegration.h"
#include "gui/integrations/CommandDesk.h"
#include "gui/integrations/GetDesk.h"
#include "gui/integrations/IntegrationRuntime.h"
#include "gui/mcp/McpIntegration.h"
#include "gui/mcp/McpServer.h"

namespace hum {

integrations::ServiceCalls* EngineHost::serviceCalls() {
    if (!env_.claimsMachineResources) return nullptr;
    if (getDesk_ == nullptr) getDesk_ = std::make_unique<integrations::GetDesk>(*this, *this, scheduler_);
    return getDesk_.get();
}

McpSwitch* EngineHost::mcp() {
    if (!env_.claimsMachineResources) return nullptr;
    if (mcp_ == nullptr) mcp_ = std::make_unique<McpServer>(*this);
    return mcp_.get();
}

McpIntegration* EngineHost::mcpIntegration() {
    auto* server = mcp();
    if (server == nullptr) return nullptr;
    if (mcpIntegration_ == nullptr) mcpIntegration_ = std::make_unique<McpIntegration>(*server);
    return mcpIntegration_.get();
}

integrations::IntegrationRuntime* EngineHost::integrationRuntime() {
    if (!env_.claimsMachineResources) return nullptr;
    if (integrationRuntime_ == nullptr) {
        integrationRuntime_ = std::make_unique<integrations::IntegrationRuntime>(*this, integrations::IntegrationRuntime::resolveInstalled);
        if (auto* builtIn = mcpIntegration()) integrationRuntime_->addBuiltIn(McpIntegration::kId, *builtIn);
        integrations::ChatIntegration::addTo(*integrationRuntime_);
    }
    return integrationRuntime_.get();
}

integrations::CommandCalls* EngineHost::commandCalls() {
    auto* runtime = integrationRuntime();
    if (runtime == nullptr) return nullptr;
    if (commandDesk_ == nullptr) commandDesk_ = std::make_unique<integrations::CommandDesk>(*this, *this, *runtime);
    return commandDesk_.get();
}

void EngineHost::attachToolCalls() {
    toolCallsToken_ = integrations::ToolCalls::instance().attach(
        [this](const std::string& id, const std::string& tool, json::Value input, json::Value target,
               integrations::Session::Progress progress, integrations::Session::Done done) -> std::int64_t {
            auto* runtime = integrationRuntime();
            if (runtime == nullptr) {
                integrations::Outcome o;
                o.error = integrations::kNoRuntime;
                if (done) done(std::move(o));
                return 0;
            }
            return runtime->run(id, tool, std::move(input), std::move(target), std::move(progress), std::move(done));
        },
        [this](std::int64_t call) {
            if (integrationRuntime_ != nullptr) integrationRuntime_->cancel(call);
        });
}

}

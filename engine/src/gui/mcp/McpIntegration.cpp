// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/mcp/McpIntegration.h"

#include <string>

#include "core/mcp/HttpExchange.h"
#include "gui/app/AppSettings.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationsStore.h"

namespace hum {

namespace {

bool fitsAPort(int port) { return port >= McpIntegration::kLowestPort && port <= McpIntegration::kHighestPort; }

}

McpIntegration::McpIntegration(McpSwitch& server) : server_(server) {
    integrations::Installed declared;
    server_.allowOnly(integrations::IntegrationsStore::installed(kId, declared) ? declared.manifest.permissions
                                                                                : std::vector<std::string>{});
    server_.setGranted([](const std::string& permission) { return integrations::IntegrationSettings::grants(kId, permission); });
}

int McpIntegration::port() {
    const int chosen = juce::String(integrations::IntegrationSettings::value(kId, kPortKey)).getIntValue();
    return fitsAPort(chosen) ? chosen : McpSwitch::kDefaultPort;
}

void McpIntegration::apply(bool on) {
    wanted_ = on;
    if (!on) {
        server_.stopListening();
        return;
    }
    if (server_.listening() && server_.port() == port()) return;
    server_.listenOn(port());
}

juce::String McpIntegration::address() const {
    return "http://127.0.0.1:" + juce::String(port()) + mcp::kEndpointPath;
}

juce::String McpIntegration::status() const {
    if (server_.listening()) return tr("mcp-server.listening", "Listening at {address}", {{"address", address()}});
    if (wanted_)
        return tr("mcp-server.port-busy", "Not listening: port {port} is in use by another app", {{"port", juce::String(port())}});
    return tr("mcp-server.off", "Off");
}

void McpIntegration::carryOverOldSettings() {
    auto& settings = AppSettings::instance();
    if (settings.getInt(kCarriedSetting, 0) != 0) return;
    settings.set(kCarriedSetting, 1);
    if (settings.getInt(McpSwitch::kEnabledSetting, 0) != 0) integrations::IntegrationSettings::setOn(kId, true);
    const int old = settings.getInt(McpSwitch::kPortSetting, McpSwitch::kDefaultPort);
    if (old != McpSwitch::kDefaultPort && fitsAPort(old))
        integrations::IntegrationSettings::setValue(kId, kPortKey, std::to_string(old));
}

}

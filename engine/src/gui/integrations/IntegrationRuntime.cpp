// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationRuntime.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <utility>

#include <HumBuildId.h>

#include "core/api/HumusApi.h"
#include "core/app/AppPaths.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationTrust.h"
#include "gui/integrations/IntegrationsStore.h"

namespace hum::integrations {

namespace {

constexpr const char* kClientName = "humus";

void logLine(const std::string& id, const std::string& line) {
    static const bool on = std::getenv("HUMUS_INTEGRATION_DEBUG") != nullptr;
    if (on) std::cout << "[integration] " << id << ": " << line << std::endl;
}

double secondsNow() { return juce::Time::getMillisecondCounterHiRes() / 1000.0; }

void postToMessageThread(std::function<void()> job) { juce::MessageManager::callAsync(std::move(job)); }

std::string filled(std::string arg, const std::string& folder) {
    for (auto at = arg.find(kIntegrationSlot); at != std::string::npos; at = arg.find(kIntegrationSlot, at + folder.size()))
        arg.replace(at, std::string(kIntegrationSlot).size(), folder);
    return arg;
}

json::Value helloFor(const Manifest& m, const std::string& folder, json::Value values) {
    return json::Value::fromMembers(
        {{"clientInfo", json::Value::fromMembers({{"name", json::Value::fromString(kClientName)},
                                                  {"version", json::Value::fromString(HUM_VERSION)}})},
         {"api", json::Value::fromString(api::humusApi().version)},
         {"integration", json::Value::fromMembers({{"id", json::Value::fromString(m.id)},
                                                   {"version", json::Value::fromString(m.version)},
                                                   {"folder", json::Value::fromString(folder)}})},
         {"settings", std::move(values)}});
}

}

IntegrationRuntime::IntegrationRuntime(AssistantHost& host, Runtimes::Resolve resolve, Runtimes::Limits limits)
    : desk_(host),
      runtimes_(
          postToMessageThread, std::move(resolve),
          [this](const std::string&, const std::string& op, const json::Value& args, Session::Reply reply) {
              desk_.submit(op, args, [reply = std::move(reply)](mcp::ToolAnswer answer) { reply(answer.text, answer.isError); });
          },
          secondsNow, logLine, limits) {
    runtimes_.setOnChange([this] { changed(); });
}

IntegrationRuntime::~IntegrationRuntime() {
    runtimes_.setOnChange(nullptr);
    stopTimer();
}

std::int64_t IntegrationRuntime::run(const std::string& id, const std::string& command, json::Value input,
                                     json::Value target, Session::Progress progress, Session::Done done) {
    if (auto* b = builtIn(id)) {
        b->run(command, std::move(done));
        return 0;
    }
    return runtimes_.run(id, command, std::move(input), std::move(target), std::move(progress), std::move(done));
}

BuiltIn* IntegrationRuntime::builtIn(const std::string& id) const {
    const auto it = builtIns_.find(id);
    return it == builtIns_.end() ? nullptr : it->second;
}

void IntegrationRuntime::stop(const std::string& id) {
    if (auto* b = builtIn(id)) b->apply(false);
    else runtimes_.stop(id);
}

void IntegrationRuntime::wake(const std::string& id) {
    if (auto* b = builtIn(id)) b->apply(true);
    else runtimes_.wake(id);
}

void IntegrationRuntime::settingsChanged(const std::string& id) {
    if (auto* b = builtIn(id)) {
        b->apply(IntegrationSettings::isOn(id));
        return;
    }
    if (Installed installed; runtimes_.running(id) && IntegrationsStore::installed(id, installed))
        runtimes_.settingsChanged(id, settingsObject(installed.manifest, IntegrationsStore::readerFor(installed.manifest, IntegrationsStore::Secrets::Values)));
}

void IntegrationRuntime::changed() {
    if (runtimes_.busy()) {
        if (!isTimerRunning()) startTimer(kTickMs);
    } else {
        stopTimer();
    }
}

bool IntegrationRuntime::resolveInstalled(const std::string& id, Launch& launch, std::string& error) {
    for (const auto& installed : IntegrationsStore::scan()) {
        if (!installed.usable() || installed.manifest.id != id) continue;
        const auto& m = installed.manifest;
        if (!IntegrationSettings::isOn(id)) {
            error = "it is switched off in the Integrations settings";
            return false;
        }
        if (m.runtime.kind != kProcessRuntime) {
            error = "it has no program of its own to run";
            return false;
        }
        if (auto refused = IntegrationTrust::enforce(installed); !refused.empty()) {
            error = std::move(refused);
            return false;
        }
        const auto* setting = m.setting(m.runtime.program);
        const auto folders = IntegrationsStore::programFolders();
        const auto program = setting != nullptr ? IntegrationsStore::programFor(m, *setting, folders).path : std::string();
        if (program.empty()) {
            error = "choose its " + (setting != nullptr && !setting->title.empty() ? setting->title : m.runtime.program)
                    + " program in the Integrations settings";
            return false;
        }
        launch.argv = {program};
        for (const auto& arg : m.runtime.args) launch.argv.push_back(filled(arg, installed.folder));
        launch.folder = installed.folder;
        launch.idleSeconds = m.runtime.idleSeconds;
        launch.permissions = m.permissions;
        launch.granted = [id](const std::string& permission) { return IntegrationSettings::grants(id, permission); };
        launch.hello = helloFor(m, installed.folder, settingsObject(m, IntegrationsStore::readerFor(m, IntegrationsStore::Secrets::Values)));
        return true;
    }
    error = "no integration named " + id + " is installed";
    return false;
}

}

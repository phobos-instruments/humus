// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/api/SchemaCheck.h"
#include "core/integrations/ClientCommands.h"
#include "core/integrations/CommandInput.h"
#include "core/integrations/SettingValues.h"
#include "core/json/Json.h"
#include "gui/api/ToolInput.h"
#include "gui/integrations/CommandCalls.h"
#include "gui/integrations/CommandMenu.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationsStore.h"
#include "gui/integrations/ServiceCalls.h"

namespace hum {

namespace {

using integrations::ClientCommand;
using integrations::CommandTarget;
using toolinput::object;

constexpr int kMostTextChars = 16000;
constexpr const char* kNotHere = "integration commands run only in the Humus app, not in the plug-in";
constexpr const char* kNoneOn =
    "No switched-on integration offers commands. The person installs one, such as Stable Diffusion, and switches it on "
    "under Settings > Integrations; its commands show here at once.";

std::vector<ClientCommand> listed() { return integrations::clientCommands(integrations::CommandMenus::instance().contributors()); }

juce::var words(const std::vector<std::string>& list) {
    juce::Array<juce::var> out;
    for (const auto& w : list) out.add(juce::String(w));
    return out;
}

juce::var emptyInput() {
    auto schema = object({{"type", "object"}});
    schema.getDynamicObject()->setProperty("properties", juce::var(new juce::DynamicObject()));
    return schema;
}

juce::var described(const ClientCommand& c) {
    auto out = object({{"integration", juce::String(c.integration)},
                       {"integration_name", juce::String(c.integrationName)},
                       {"command", juce::String(c.command.id)},
                       {"title", juce::String(c.command.title)},
                       {"description", juce::String(c.command.description)},
                       {"input", c.command.input.isObject() ? toolinput::asVar(c.command.input) : emptyInput()},
                       {"result", juce::String(c.command.result)},
                       {"on", words(c.on)}});
    if (!c.makes.empty()) out.getDynamicObject()->setProperty("makes", words(c.makes));
    return out;
}

juce::String notListed(const std::string& integration, const std::string& command, const std::vector<ClientCommand>& all) {
    juce::StringArray names;
    for (const auto& c : all) names.add(juce::String(c.integration) + " " + juce::String(c.command.id));
    const auto asked = "'" + juce::String(command) + "' of '" + juce::String(integration) + "'";
    if (names.isEmpty()) return "error: " + asked + " is not offered. " + kNoneOn;
    return "error: " + asked + " is not offered, or its integration is switched off; these are: " + names.joinIntoString(", ");
}

std::optional<json::Value> inputFor(const ClientCommand& c, const juce::var& given, juce::String& error) {
    if (!c.command.input.isObject()) return json::Value::fromMembers({});
    const auto asked = toolinput::fromVar(given);
    if (!asked.isNull() && !asked.isObject()) {
        error = toolinput::wrong("input", "must be an object shaped by the command's input schema");
        return std::nullopt;
    }
    auto input = integrations::filledInput(c.command.input, asked);
    if (const auto problems = api::schemaProblems(c.command.input, input); !problems.empty()) {
        error = "error: the input does not fit " + juce::String(c.command.id) + ": " + toolinput::problemAt(problems.front());
        return std::nullopt;
    }
    return input;
}

bool offeredOn(BrickHost& host, const ClientCommand& c, const std::string& box) {
    for (const auto& e : integrations::boxCommandOffer(host, box).entries)
        if (e.integration == c.integration && e.command.id == c.command.id) return true;
    return false;
}

juce::String answerOf(const ClientCommand& c, const integrations::ClientAnswer& a) {
    if (!a.ok) return "error: " + juce::String(a.error);
    if (!a.file.empty())
        return toolinput::jsonText(object({{"said", "made " + toolinput::fileName(a.file)}, {"file", juce::String(a.file)}}));
    if (c.command.result == integrations::kTextResult) {
        auto text = juce::String(a.text);
        if (text.length() > kMostTextChars) text = text.substring(0, kMostTextChars) + "...";
        return toolinput::jsonText(object({{"said", juce::String(c.command.title) + " answered"}, {"text", text}}));
    }
    return toolinput::jsonText(object({{"said", juce::String(c.command.title) + " finished"}}));
}

}

std::optional<CommandTarget> ToolRunner::commandTarget(const ClientCommand& c, const std::string& box, juce::String& error) {
    const auto title = "'" + juce::String(c.command.title) + "'";
    if (!box.empty()) {
        if (host_.model().byName(box) == nullptr) {
            error = unknownNode(juce::String(box));
            return std::nullopt;
        }
        if (!c.runsOn(integrations::kOnBox)) {
            error = "error: " + title + " does not run on a box; leave name out"
                    + (c.command.result == integrations::kFileResult ? juce::String(", and put the file it makes in a box with set_param_text")
                                                                    : juce::String());
            return std::nullopt;
        }
        if (!offeredOn(host_, c, box)) {
            error = "error: " + title + " is not offered on '" + juce::String(box) + "'";
            return std::nullopt;
        }
        return CommandTarget{integrations::kOnBox, box, {}, {}};
    }
    if (c.runsOn(integrations::kOnCanvas)) return CommandTarget{integrations::kOnCanvas, {}, {}, {}};
    if (c.runsOn(integrations::kOnSlot)) return CommandTarget{integrations::kOnSlot, {}, {}, c.makes.empty() ? std::string() : c.makes.front()};
    error = "error: " + title + " runs on a box: give that box's name in name";
    return std::nullopt;
}

bool ToolRunner::costsUnallowed(const ClientCommand& c) {
    if (!c.command.mayCost() || integrations::IntegrationSettings::aiClientsMay(c.integration)) return false;
    integrations::Installed installed;
    if (!integrations::IntegrationsStore::installed(c.integration, installed)) return false;
    const auto& m = installed.manifest;
    return integrations::paidNow(c.command.paid, m.settings, integrations::IntegrationsStore::readerFor(m));
}

std::vector<ClientCommand> ToolRunner::offeredCommands() {
    return host_.commandCalls() != nullptr ? listed() : std::vector<ClientCommand>();
}

bool ToolRunner::canMakeSound() {
    const auto* calls = host_.serviceCalls();
    return calls != nullptr && calls->canMakeSound();
}

juce::String ToolRunner::commandsTool() {
    juce::Array<juce::var> out;
    const bool here = host_.commandCalls() != nullptr;
    if (here)
        for (const auto& c : listed()) out.add(described(c));
    auto answer = object({{"commands", out}});
    if (out.isEmpty()) answer.getDynamicObject()->setProperty("note", here ? kNoneOn : kNotHere);
    return toolinput::jsonText(answer);
}

void ToolRunner::runCommandAsync(const ToolCall& c, Done done) {
    auto* calls = host_.commandCalls();
    if (calls == nullptr) {
        done("error: " + juce::String(kNotHere));
        return;
    }
    const auto integration = toolinput::text(c.input, "integration");
    const auto command = toolinput::text(c.input, "command");
    const auto all = listed();
    const auto* found = integrations::findClientCommand(all, integration, command);
    if (found == nullptr) {
        done(notListed(integration, command, all));
        return;
    }
    if (forAiClient_ && costsUnallowed(*found)) {
        const juce::String name(found->integrationName);
        done("error: " + juce::String(found->command.title) + " with " + name + " costs the person money each time, and they have not let "
             "AI clients use it; they allow it with 'AI clients may use this' in its settings (Settings > Integrations > " + name
             + " > the gear)");
        return;
    }
    juce::String error;
    auto input = inputFor(*found, c.input["input"], error);
    const auto target = input ? commandTarget(*found, toolinput::text(c.input, "name"), error) : std::nullopt;
    if (!target) {
        done(error);
        return;
    }
    const integrations::MenuEntry entry{found->integration, found->integrationName, {}, found->command};
    calls->runForClient(entry, *target, std::move(*input), [chosen = *found, done, alive = alive_](integrations::ClientAnswer a) {
        if (*alive) done(answerOf(chosen, a));
    });
}

}

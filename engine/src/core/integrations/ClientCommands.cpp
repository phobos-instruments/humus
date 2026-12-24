// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/ClientCommands.h"

#include <algorithm>

namespace hum::integrations {

namespace {

constexpr const char* kSlotKey = "slot";

void addOnce(std::vector<std::string>& into, const std::string& word) {
    if (std::find(into.begin(), into.end(), word) == into.end()) into.push_back(word);
}

void addPlace(ClientCommand& c, const MenuSpec& menu) {
    addOnce(c.on, menu.on);
    if (menu.on != kOnSlot) return;
    for (const auto& [key, words] : menu.when)
        if (key == kSlotKey)
            for (const auto& w : words) addOnce(c.makes, w);
}

}

bool ClientCommand::runsOn(const std::string& place) const { return std::find(on.begin(), on.end(), place) != on.end(); }

std::vector<ClientCommand> offeredCommands(const Contributor& contributor) {
    std::vector<ClientCommand> out;
    for (const auto& command : contributor.contributes.commands) {
        ClientCommand c{contributor.integration, contributor.name, command, {}, {}};
        for (const auto& menu : contributor.contributes.menus)
            if (menu.command == command.id) addPlace(c, menu);
        if (!c.on.empty()) out.push_back(std::move(c));
    }
    return out;
}

std::vector<ClientCommand> clientCommands(const std::vector<Contributor>& switchedOn) {
    std::vector<ClientCommand> out;
    for (const auto& contributor : switchedOn)
        for (auto& c : offeredCommands(contributor)) out.push_back(std::move(c));
    return out;
}

const ClientCommand* findClientCommand(const std::vector<ClientCommand>& listed, const std::string& integration,
                                       const std::string& command) {
    for (const auto& c : listed)
        if (c.integration == integration && c.command.id == command) return &c;
    return nullptr;
}

}

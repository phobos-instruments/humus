// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/integrations/CommandMenus.h"

namespace hum::integrations {

struct ClientCommand {
    std::string integration;
    std::string integrationName;
    CommandSpec command;
    std::vector<std::string> on;
    std::vector<std::string> makes;

    bool runsOn(const std::string& place) const;
};

std::vector<ClientCommand> offeredCommands(const Contributor& contributor);
std::vector<ClientCommand> clientCommands(const std::vector<Contributor>& switchedOn);
const ClientCommand* findClientCommand(const std::vector<ClientCommand>& listed, const std::string& integration,
                                       const std::string& command);

}

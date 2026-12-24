// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <ostream>
#include <string>
#include <vector>

namespace hum::integrations {

int runIntegrationCommand(const std::vector<std::string>& args, std::ostream& out);
bool isIntegrationCommand(const std::string& sub);

}

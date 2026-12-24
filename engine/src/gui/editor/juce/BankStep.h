// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

namespace hum {

class ModelHost;

namespace banksteps {

bool step(ModelHost& host, const std::string& organism, const std::string& param, int direction);

}

}

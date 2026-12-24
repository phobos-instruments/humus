// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/json/Json.h"

namespace hum::api {

std::vector<std::string> schemaProblems(const json::Value& schema, const json::Value& value);

}

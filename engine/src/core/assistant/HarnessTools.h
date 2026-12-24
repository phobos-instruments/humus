// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <optional>
#include <string>
#include <vector>

#include "core/json/Json.h"

namespace hum::harness {

inline constexpr const char* kCannotDo = "cannot_do";
inline constexpr const char* kLoad = "load";

enum class Reason { NotInHumus, NeedsIntegration, NeedsTarget };

struct CannotDo {
    std::string asked;
    Reason reason = Reason::NotInHumus;
    std::string nearest;
};

json::Value cannotDoTool();
std::optional<CannotDo> cannotDoOf(const json::Value& input);
std::string lookFirstNote(const std::vector<std::string>& boxes);
bool isHarnessTool(const std::string& name);

}

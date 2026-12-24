// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/assistant/ToolRegistry.h"
#include "core/integrations/ClientCommands.h"
#include "core/json/Json.h"

namespace hum::harness {

inline constexpr const char* kMakers = "makers";
inline constexpr const char* kMakeSound = "make_sound";
inline constexpr const char* kRunCommand = "run_command";
inline constexpr const char* kBoxKey = "name";

std::string toolNameOf(const std::string& command, const std::string& integration, const ToolRegistry& taken);
void addIntegrationTools(ToolRegistry& registry, const std::vector<integrations::ClientCommand>& commands);
ToolRegistry assistantRegistry(const std::vector<std::string>& skills, const std::vector<integrations::ClientCommand>& commands, bool makeSound);
std::string makersLine(const ToolRegistry& registry);
json::Value commandCallInput(const ToolEntry& entry, const json::Value& input);

}

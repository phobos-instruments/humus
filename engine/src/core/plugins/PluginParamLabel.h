// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "core/params/ParamSchema.h"
#include "core/plugins/PluginNode.h"

namespace hum {

inline std::string shownParamName(const PluginNode* node, const std::vector<ParamDesc>& schema, const std::string& param) {
    if (node == nullptr) return param;
    for (std::size_t i = 0; i < schema.size(); ++i)
        if (schema[i].name == param) {
            auto label = node->paramLabel((int) i);
            return label.empty() ? param : label;
        }
    return param;
}

}

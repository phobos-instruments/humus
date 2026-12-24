// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "gui/integrations/IntegrationsStore.h"

namespace hum::integrations {

class IntegrationEdits {
public:
    static juce::File originalOf(const std::string& id);
    static bool hasOriginal(const std::string& id);
    static void keepOriginal(const Installed& installed);
    static void keepMissingOriginal(const Installed& installed);
    static void forgetOriginal(const std::string& id);
    static std::vector<std::string> changed(const Installed& installed);
    static bool restore(const std::string& id, std::string& error);
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/integrations/IntegrationFacts.h"

namespace hum::integrations {

class IntegrationPermissionList : public juce::Component {
public:
    IntegrationPermissionList(const std::vector<PermissionAsked>& asked, bool choosable);
    ~IntegrationPermissionList() override;

    std::function<void(const std::string& permission, bool allowed)> onChoice;

    int layoutTo(int width);
    juce::Point<int> tickForTest(const std::string& permission) const;
    juce::Button* rowForTest(const std::string& permission) const;

private:
    class Row;
    std::vector<std::unique_ptr<Row>> rows_;
};

}

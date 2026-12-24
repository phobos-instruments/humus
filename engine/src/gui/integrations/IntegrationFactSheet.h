// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/integrations/IntegrationFacts.h"
#include "gui/integrations/IntegrationPermissionList.h"

namespace hum::integrations {

class IntegrationFactSheet : public juce::Component {
public:
    static constexpr int kPad = 16;

    IntegrationFactSheet(const Summary& summary, juce::String heading, bool choosable);

    IntegrationPermissionList& permissions() { return permissions_; }
    int layoutTo(int width);
    void paint(juce::Graphics& g) override;

private:
    struct Block {
        juce::Rectangle<float> area;
        juce::TextLayout layout;
    };

    int addFacts(const std::vector<Fact>& facts, int width, int y);
    void addBlock(const juce::String& text, const juce::Font& font, juce::Colour colour, juce::Rectangle<int> area);

    const Summary& summary_;
    juce::String heading_;
    IntegrationPermissionList permissions_;
    std::vector<Block> blocks_;
};

}

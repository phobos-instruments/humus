// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/help/GuideBody.h"

namespace hum::integrations {

class IntegrationReadMe : public juce::Component {
public:
    static constexpr int kWidth = 640;
    static constexpr int kHeight = 600;

    explicit IntegrationReadMe(const std::string& markdown);

    const GuideBody& bodyForTest() const { return body_; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    GuideBody body_;
    juce::Viewport viewport_;
};

}

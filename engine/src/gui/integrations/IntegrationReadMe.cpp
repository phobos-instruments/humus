// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationReadMe.h"

#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr int kMargin = 12;

}

IntegrationReadMe::IntegrationReadMe(const std::string& markdown)
    : body_(juce::String::fromUTF8(markdown.c_str()), help_detail::Dialect::Page) {
    viewport_.setViewedComponent(&body_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);
    setSize(kWidth, kHeight);
}

void IntegrationReadMe::paint(juce::Graphics& g) { g.fillAll(Palette::background); }

void IntegrationReadMe::resized() {
    viewport_.setBounds(getLocalBounds().reduced(kMargin));
    body_.layoutTo(viewport_.getMaximumVisibleWidth(), 0);
}

}

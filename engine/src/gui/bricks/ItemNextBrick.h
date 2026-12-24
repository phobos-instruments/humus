// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/bricks/PolledBrick.h"
#include "gui/editor/BrickBindings.h"
#include "gui/editor/lists/ItemListModel.h"
#include "hum/LayoutSpec.h"

namespace hum {

class ItemNextBrick : public PolledBrick {
public:
    ItemNextBrick(BrickHost& host, std::string organism, const Bindings& bound, const LayoutSpec::Control& spec);

    int preferredContentWidth() const override { return width_; }
    int preferredContentHeight(int) const override { return height_; }
    void paint(juce::Graphics& g) override;
    void reloadValues() override;
    const std::string& shown() const { return shown_; }

private:
    void poll() override;

    lists::ItemListModel model_;
    juce::String label_;
    std::string shown_;
    int width_ = 0, height_ = 0;
};

}

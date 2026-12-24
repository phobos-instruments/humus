// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/sheet/SheetCard.h"

namespace hum {

class TallPage : public juce::Component {
public:
    std::function<void()> onHeight;

    virtual int preferredHeight(int width) = 0;

    void lookAndFeelChanged() override {
        sheet::recolour(*this);
        repaint();
    }

protected:
    void changedHeight() {
        resized();
        repaint();
        if (onHeight) onHeight();
    }
};

class PageScroll : public juce::Viewport {
public:
    void hold(TallPage& page) {
        page_ = &page;
        setViewedComponent(&page, false);
        setScrollBarsShown(true, false);
        page.onHeight = [this] { fit(); };
        fit();
    }

    void resized() override {
        juce::Viewport::resized();
        fit();
    }

private:
    void fit() {
        if (page_ == nullptr || getWidth() <= 0) return;
        const int wide = getWidth() - getScrollBarThickness();
        page_->setSize(wide, std::max(page_->preferredHeight(wide), getHeight()));
    }

    TallPage* page_ = nullptr;
};

}

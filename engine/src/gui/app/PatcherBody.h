// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/app/Dock.h"
#include "gui/style/IconButton.h"

namespace hum {

class PatcherBody : public juce::Component, private juce::ComponentListener {
public:
    enum class Shelf { Open, Folded, Away };

    static constexpr int kOpenSide = 22;
    static constexpr int kOpenInset = 8;
    static constexpr int kListLeast = 160;
    static constexpr int kCanvasLeast = 200;

    explicit PatcherBody(juce::Component& canvas);
    ~PatcherBody() override;

    DockPane& listPane() { return list_; }
    void setShelf(Shelf shelf);
    Shelf shelf() const { return shelf_; }
    void setListWidth(int width);
    void setOpenerShown(bool shown);
    int listWidth() const { return listW_; }
    int cover() const { return cover_; }
    void applyTexts();

    std::function<void()> onUnfold, onFold, onDetachList, onWidthChosen;
    std::function<void(int)> onCoverChanged;

    juce::Rectangle<int> listBoundsForTest() const { return list_.isVisible() ? list_.getBounds() : juce::Rectangle<int>{}; }
    juce::Rectangle<int> openBoundsForTest() const { return open_.isVisible() ? open_.getBounds() : juce::Rectangle<int>{}; }
    juce::Button& openButtonForTest() { return open_; }
    int visibleBottomForTest() const { return visibleBottom(); }

    void resized() override;

private:
    class OpenButton : public IconButton {
    public:
        OpenButton() : IconButton(IconGlyph::DockLeft, {}) {}
        void paintButton(juce::Graphics& g, bool over, bool down) override;
    };

    class ListEdge : public SplitterBar {
    public:
        ListEdge() : SplitterBar(SplitterBar::Vertical) {}
        void paint(juce::Graphics& g) override;
    };

    void componentVisibilityChanged(juce::Component&) override { resized(); }
    int listSpan() const;
    int visibleBottom() const;
    void setCover(int cover);

    juce::Component& canvas_;
    DockPane list_{"Organisms"};
    ListEdge split_;
    OpenButton open_;
    Shelf shelf_ = Shelf::Folded;
    int listW_ = 230;
    bool openerShown_ = false;
    int cover_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatcherBody)
};

}

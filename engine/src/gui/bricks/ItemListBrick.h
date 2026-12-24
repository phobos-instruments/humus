// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <memory>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/bricks/ListDetail.h"
#include "gui/bricks/PolledBrick.h"
#include "gui/editor/BrickBindings.h"
#include "gui/editor/lists/ItemListModel.h"
#include "hum/LayoutSpec.h"

namespace hum {

class ItemListBrick : public PolledBrick {
public:
    static constexpr int kTitle = 14, kHeader = 24, kRow = 28, kRowGap = 4, kPadColumns = 4, kPadHeight = 62;
    static constexpr int kGap = 6, kInset = 8, kSegment = 50, kChip = 52, kGo = 40, kSummary = 118;
    static constexpr int kCross = 24, kChipHeight = 18;

    ItemListBrick(BrickHost& host, std::string organism, const Bindings& bound, const LayoutSpec::Control& spec);

    void reloadValues() override;
    int preferredContentWidth() const override { return width_; }
    int preferredContentHeight(int) const override { return height_; }
    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    enum class Part { None, Row, Chip, Go, ListView, PadsView };
    struct Hit {
        int item = -1;
        Part part = Part::None;
    };
    Hit hitAt(juce::Point<int> p) const;
    juce::Rectangle<int> itemBounds(int item) const;
    lists::ItemListModel& model() { return model_; }
    ListDetail* detail() { return detail_.get(); }
    juce::String chipTextForTest(int item) const { return chipText(item); }
    juce::Rectangle<int> selectedChipForTest() const { return selectedChip(); }

private:
    void poll() override;
    juce::Rectangle<int> listCard() const;
    juce::Rectangle<int> selectedCard() const;
    juce::Rectangle<int> headerOf(juce::Rectangle<int> card) const;
    juce::Rectangle<int> body() const;
    juce::Rectangle<int> segment(bool pads) const;
    juce::Rectangle<int> selectedChip() const;
    std::string mappedBy(int item) const;
    juce::String chipText(int item) const;
    void showDetail();
    int visibleLines() const;
    void paintCard(juce::Graphics& g, juce::Rectangle<int> card, const juce::String& title) const;
    void paintSegments(juce::Graphics& g) const;
    void paintRow(juce::Graphics& g, int item, juce::Rectangle<int> r) const;
    void paintPad(juce::Graphics& g, int item, juce::Rectangle<int> r) const;
    void paintChip(juce::Graphics& g, int item, juce::Rectangle<float> r) const;
    void paintProgress(juce::Graphics& g, int item, juce::Rectangle<int> r) const;
    void paintSelectedHeader(juce::Graphics& g) const;
    void itemMenu(int item, juce::Point<int> at);
    void askName(int item);
    void syncButtons();
    void syncNameField();
    std::string signature() const;
    juce::String itemTitle(int item) const;

    lists::ItemListModel model_;
    juce::TextButton addButton_, deleteButton_;
    juce::TextEditor nameField_;
    juce::String label_;
    std::unique_ptr<ListDetail> detail_;
    int detailHeight_ = 0;
    int width_ = 0, height_ = 0;
    int scroll_ = 0;
    std::string seen_;
};

}

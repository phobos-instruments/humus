// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/bricks/ListDetail.h"
#include "gui/editor/lists/CueCommandsModel.h"
#include "gui/editor/lists/SectionGroups.h"

namespace hum {

class CueCommandRow;

struct BoxChoice {
    std::string box;
    juce::String label;
};

struct ValueChoice {
    double value;
    juce::String label;
};

class CueCommandsView : public ListDetail {
public:
    static constexpr int kRow = 28, kGap = 4, kAddHeight = 24, kAddWidth = 120;

    CueCommandsView(BrickHost& host, std::string organism, std::string listParam);
    ~CueCommandsView() override;

    void showItem(int item) override;
    std::string summary(int item) const override { return model_.summary(item); }
    void poll() override;
    void paint(juce::Graphics& g) override;
    void resized() override;

    lists::CueCommandsModel& model() { return model_; }
    int rowCount() const { return (int) rows_.size(); }
    CueCommandRow* rowForTest(int i) { return i >= 0 && i < rowCount() ? rows_[(std::size_t) i].get() : nullptr; }
    std::vector<BoxChoice> boxChoices() const;
    std::vector<lists::ControlGroup> controlGroups(const std::string& box) const;
    bool isPseudo(const std::string& box) const;
    CueRange rangeOf(const std::string& box, const std::string& param) const;
    std::vector<ValueChoice> choicesOf(const std::string& box, const std::string& param) const;
    juce::String boxLabel(const std::string& box) const;
    juce::Colour tint() const;

private:
    void rebuild();
    void sync();
    void layoutContent();

    BrickHost& host_;
    std::string organism_;
    lists::CueCommandsModel model_;
    juce::Viewport viewport_;
    juce::Component content_;
    juce::TextButton addButton_;
    std::vector<std::unique_ptr<CueCommandRow>> rows_;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum {

struct PickRow {
    std::string source;
    juce::String name;
    juce::String where;
    std::uint64_t bytes = 0;
    juce::String why;
    bool ticked = true;

    bool tickable() const { return why.isEmpty(); }
};

struct PickOffer {
    juce::String heading;
    juce::String action;
    bool goesWithNone = false;
    std::vector<PickRow> rows;
};

class FilePickWindow : public juce::Component, private juce::ListBoxModel {
public:
    std::function<void(std::vector<std::string> ticked, std::vector<std::string> unticked)> onConfirm;
    std::function<void()> onCancel;

    explicit FilePickWindow(PickOffer offer);

    void tickAll(bool ticked);
    void toggle(int row);
    std::vector<std::string> sources(bool ticked) const;
    juce::String totalText() const;
    bool canConfirm() const;
    void confirm();
    int rowCount() const { return (int) offer_.rows.size(); }
    const PickRow& rowAt(int row) const { return offer_.rows[(size_t) row]; }

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) override;
    void listBoxItemClicked(int row, const juce::MouseEvent&) override;
    void refresh();

    PickOffer offer_;
    juce::Label heading_;
    juce::Label total_;
    juce::ListBox list_;
    juce::TextButton all_;
    juce::TextButton none_;
    juce::TextButton cancel_;
    juce::TextButton go_;
};

}

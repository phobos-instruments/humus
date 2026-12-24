// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/editor/SizeChoices.h"

namespace hum {

class SizePanel : public juce::Component {
public:
    using Create = std::function<void(const std::string&)>;

    explicit SizePanel(std::string cls);

    static bool offers(const std::string& cls);
    static void show(juce::Rectangle<int> screenAnchor, const std::string& cls, Create onCreate);
    static SizePanel* showing();

    Create onCreate;

    void resized() override;
    void paint(juce::Graphics& g) override;
    bool keyPressed(const juce::KeyPress& k) override;
    void parentHierarchyChanged() override;

    const std::string& chosenClass() const { return chosen_; }
    juce::ComboBox* comboForTest(const std::string& name);
    bool setOption(const std::string& name, const std::string& option);
    std::optional<juce::Rectangle<int>> optionScreenBounds(const std::string& name);
    juce::Rectangle<int> createScreenBounds() const { return createBtn_.getScreenBounds(); }
    void pressCreate() { create(); }
    void dismiss();

private:
    struct Row {
        sizes::Choice choice;
        std::unique_ptr<juce::ComboBox> combo;
    };

    void choose();
    void create();
    void drawPreview(juce::Graphics& g, juce::Rectangle<int> area) const;

    std::string picked_;
    std::string chosen_;
    std::string problem_;
    std::vector<Row> rows_;
    juce::TextButton createBtn_;
    juce::TextButton cancelBtn_;
    juce::Rectangle<int> preview_;
};

}

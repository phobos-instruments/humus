// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/graph/BoxSearch.h"
#include "io/PatchDocument.h"

namespace hum {

class FindBoxPalette : public juce::Component, private juce::ListBoxModel {
public:
    using ModelSource = std::function<const PatchDocumentModel&()>;
    using Pick = std::function<void(const std::string& name, const std::string& query)>;

    FindBoxPalette(ModelSource model, const std::string& lastQuery, Pick onPick);
    ~FindBoxPalette() override;

    static void show(juce::Rectangle<int> screenAnchor, ModelSource model,
                     const std::string& lastQuery, Pick onPick);
    static FindBoxPalette* open();

    void resized() override;
    void parentHierarchyChanged() override;

    void typeForTest(const juce::String& text);
    bool keyForTest(const juce::KeyPress& k);
    std::vector<std::string> shownForTest() const;

private:
    struct SearchBox : juce::TextEditor {
        std::function<bool(const juce::KeyPress&)> onNav;
        bool keyPressed(const juce::KeyPress& k) override {
            if (onNav && onNav(k)) return true;
            return juce::TextEditor::keyPressed(k);
        }
    };

    static constexpr int kRowH = 24;
    static constexpr int kMaxRows = 10;
    static constexpr int kWidth = 360;

    bool navigate(const juce::KeyPress& k);
    void refilter();
    void pick(int row);
    void dismiss();
    juce::String tagOf(const BoxMatch& m) const;

    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override;
    void listBoxItemClicked(int row, const juce::MouseEvent&) override { pick(row); }

    ModelSource model_;
    Pick onPick_;
    std::vector<BoxMatch> shown_;
    SearchBox search_;
    juce::ListBox list_;
};

}

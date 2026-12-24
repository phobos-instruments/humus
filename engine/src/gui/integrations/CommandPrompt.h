// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/integrations/CommandInput.h"
#include "core/integrations/CommandMenus.h"

namespace hum::integrations {

class CommandPrompt : public juce::Component {
public:
    using Run = std::function<void(json::Value input)>;

    static constexpr int kWidth = 420;
    static constexpr int kMargin = 8;
    static constexpr int kTitleH = 18;
    static constexpr int kLabelH = 18;
    static constexpr int kFieldH = 24;
    static constexpr int kGap = 6;
    static constexpr int kButtonW = 72;

    static void show(juce::Rectangle<int> anchor, const MenuEntry& entry, Run onRun);

    CommandPrompt(const MenuEntry& entry, Run onRun);
    ~CommandPrompt() override;

    json::Value input() const;
    std::string problem() const;

    void typeForTest(const std::string& key, const std::string& text);
    bool runForTest() { return run(); }

    void visibilityChanged() override;
    void resized() override;

private:
    struct Row;

    std::string typed(const Row& row) const;
    void addRow(InputField field);
    void changed();
    bool run();

    json::Value schema_;
    Run onRun_;
    juce::Label title_;
    std::vector<std::unique_ptr<Row>> rows_;
    juce::Label problem_;
    juce::TextButton runBtn_;
    juce::CallOutBox* box_ = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CommandPrompt)
};

}

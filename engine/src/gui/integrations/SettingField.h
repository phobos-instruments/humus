// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/integrations/SettingFields.h"
#include "gui/integrations/ModelShelf.h"
#include "gui/sheet/SegmentedChoice.h"
#include "gui/sheet/SheetButton.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

class SettingField : public juce::Component {
public:
    static constexpr int kLabelW = 150;
    static constexpr int kRowH = 40;
    static constexpr int kControlH = 28;
    static constexpr int kNumberW = 120;
    static constexpr int kShelfHeadH = 30;

    SettingField(SettingSpec spec, const std::string& stored);
    ~SettingField() override;

    std::function<void(const std::string& text)> onCommit;
    std::function<void()> onAsk;
    std::function<void(const std::string& option)> onDownload, onStop;

    const SettingSpec& spec() const { return spec_; }
    void setOptions(std::vector<Option> options);
    const std::string& stored() const { return committed_; }
    void setStored(const std::string& stored);
    void setProblem(const juce::String& problem);
    const juce::String& problem() const { return problem_; }
    void setNeed(const juce::String& need);
    const juce::String& need() const { return need_; }
    void setAsking(bool asking);
    bool isShelf() const { return shelf_ != nullptr; }
    ModelShelf* shelf() const { return shelf_.get(); }
    void setFree(double bytes);
    void showHead();
    int preferredHeight() const;
    void letAsk(bool can);
    std::vector<std::string> optionValues() const;
    juce::StringArray optionsShownForTest() const;
    void commitForTest(const std::string& text);
    void typeForTest(const std::string& text);
    juce::TextButton* sideForTest() const { return side_.get(); }
    juce::String textForTest() const { return text_ != nullptr ? text_->getText() : juce::String(); }
    bool markedForTest() const { return label_.findColour(juce::Label::textColourId) == Palette::warnAmber(); }

    void resized() override;

private:
    void commit(const std::string& text);
    void choose();
    void ask();
    void offerToAsk();
    void mark();
    void showEnd();
    void makeChoice();
    int chosenIndex() const;

    SettingSpec spec_;
    std::string committed_;
    juce::Label label_;
    std::unique_ptr<juce::TextEditor> text_;
    std::unique_ptr<juce::ComboBox> choice_;
    std::unique_ptr<SheetTick> flag_;
    std::unique_ptr<SegmentedChoice> segments_;
    std::unique_ptr<ModelShelf> shelf_;
    std::unique_ptr<juce::Label> head_;
    double free_ = 0.0;
    bool asking_ = false;
    std::unique_ptr<SheetButton> side_;
    std::unique_ptr<juce::FileChooser> chooser_;
    std::vector<Option> options_;
    juce::String problem_, need_;
    bool mayAsk_ = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingField)
};

}

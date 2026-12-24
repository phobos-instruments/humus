// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/integrations/SettingFields.h"

namespace hum::integrations {

struct ModelDownload;

class ModelShelf : public juce::Component {
public:
    static constexpr int kRowH = 48;
    static constexpr int kMostRows = 6;
    static constexpr int kFewestRows = 2;

    using Find = std::function<const ModelDownload*(const std::string& option)>;

    ModelShelf();
    ~ModelShelf() override;

    std::function<void(const std::string& option)> onPick, onDownload, onStop;

    void setOptions(const std::vector<Option>& options, bool sure = true);
    void setChosen(const std::string& option);
    void setFind(Find find) { find_ = std::move(find); }
    void letDownload(bool can);
    void refresh();
    void setWaiting(const juce::String& words);
    int preferredHeight() const { return rows_ * kRowH; }

    juce::StringArray wordsForTest() const;
    juce::StringArray cutForTest() const;
    juce::TextButton* actionForTest(const std::string& option) const;
    void clickForTest(const std::string& option);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    class Row;

    Row* row(const std::string& option) const;
    void layOutRows();

    std::vector<std::unique_ptr<Row>> shelf_;
    juce::Component list_;
    juce::Viewport viewport_;
    juce::String waiting_;
    std::string chosen_;
    Find find_;
    bool mayDownload_ = true, sure_ = true;
    int rows_ = kMostRows;
    bool sized_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModelShelf)
};

}

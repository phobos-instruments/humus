// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/integrations/SettingValues.h"
#include "gui/integrations/IntegrationsStore.h"
#include "gui/integrations/SettingCalls.h"
#include "gui/integrations/SettingField.h"

namespace hum {
class FoldHeader;
}

namespace hum::integrations {

struct SettingStatus {
    juce::String text;
    bool warns = false;
};

class SettingFieldList : public juce::Component, private juce::ChangeListener {
public:
    enum class Shape { Plain, Sheet };

    static std::vector<std::string> everyKeyOf(const Manifest& manifest);

    SettingFieldList(const Manifest& manifest, const std::vector<std::string>& keys, IntegrationRuntime* runtime,
                     Shape shape = Shape::Plain);
    ~SettingFieldList() override;

    std::function<void(const std::string& key)> onSaved;
    std::function<void()> onChanged;
    std::function<void()> onAsked;

    const std::string& integration() const { return manifest_.id; }
    SettingCalls& calls() { return calls_; }
    int preferredHeight() const;
    void reread();
    void say(const juce::String& answer, bool warns);
    SettingStatus status() const;
    void showStatusOn(juce::Label& line) const;
    bool needsPrograms() const;
    std::optional<bool> answers() const { return answers_; }

    bool shownForTest(const std::string& key) const;
    void commitForTest(const std::string& key, const std::string& text);
    void typeForTest(const std::string& key, const std::string& text);
    juce::TextButton* sideForTest(const std::string& key) const;
    bool markedForTest(const std::string& key) const;
    juce::String textForTest(const std::string& key) const;
    std::string storedForTest(const std::string& key) const;
    std::vector<std::string> optionsForTest(const std::string& key) const;
    juce::StringArray optionsShownForTest(const std::string& key) const;
    int pendingForTest() const { return calls_.pending(); }
    ModelShelf* shelfForTest(const std::string& key) const;
    bool programsShownForTest() const;
    void openProgramsForTest();

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct Layout {
        std::vector<std::pair<SettingField*, juce::Rectangle<int>>> fields;
        std::vector<juce::Rectangle<int>> cards;
        juce::Rectangle<int> fold;
        int height = 0;
    };

    static constexpr int kCardInset = 14;
    static constexpr int kCardPad = 4;
    static constexpr int kBlockGap = 10;

    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    Layout layOut(int width) const;
    bool folds(const SettingField& f) const;
    void showFold();
    juce::String failedDownload() const;
    SettingField* field(const std::string& key) const;
    void save(SettingField& f, const std::string& typed);
    bool alreadySo(const SettingSpec& s, const std::string& path) const;
    void refresh();
    void askForOptions();
    void followDownloads(SettingField& f);
    void ask(const std::string& command, const std::string& asker);
    void answered(const std::string& command, const std::string& asker, const Outcome& o);
    juce::String listedBy(const std::string& command, int count) const;

    Manifest manifest_;
    StoredSetting stored_;
    std::vector<std::unique_ptr<SettingField>> fields_;
    SettingCalls calls_;
    std::map<std::string, int> turns_;
    IntegrationRuntime* runtime_;
    Shape shape_;
    std::unique_ptr<FoldHeader> fold_;
    std::shared_ptr<juce::ChangeBroadcaster> news_;
    int finished_ = 0;
    std::optional<bool> answers_;
    SettingStatus answer_;
    bool pressed_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingFieldList)
};

}

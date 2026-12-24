// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/integrations/Ask.h"
#include "gui/integrations/Makers.h"
#include "gui/sheet/SheetButton.h"
#include "gui/style/IconButton.h"

namespace hum {

namespace integrations { class ModelDownloads; }
class AssistantHost;

class MakerPicker : public juce::Component, private juce::ChangeListener {
public:
    enum class Standing { Unknown, Ready, Trouble, Blocked };

    static constexpr int kRowH = 28;
    static constexpr int kStateH = 36;
    static constexpr int kHeaderH = 36;
    static constexpr int kDot = 8;
    static constexpr int kGearW = 28;

    MakerPicker(AssistantHost& host, integrations::Service service, const juce::String& label, int labelWidth);
    ~MakerPicker() override;

    std::function<void()> onChanged;
    std::function<void()> onOpenIntegrations;

    void useHeaderLook();
    void look();
    void refresh();
    const integrations::Maker& maker() const { return maker_; }
    Standing standing() const { return standing_; }
    juce::String stateText() const { return state_.getText(); }
    int preferredHeight() const;

    void resized() override;
    void paint(juce::Graphics& g) override;

    juce::StringArray itemsForTest();
    void pickForTest(const std::string& id, const std::optional<std::string>& model) { pick(id, model); }
    juce::String textForTest() const { return choice_.getButtonText(); }
    juce::String wordForTest() const { return word_.isVisible() ? word_.getText() : juce::String(); }
    bool bannerForTest() const { return banner(); }
    void pressGearForTest() { if (gear_.onClick) gear_.onClick(); }
    juce::String fixForTest() const { return fix_.isVisible() ? fix_.getButtonText() : juce::String(); }
    void pressFixForTest() { if (fix_.onClick) fix_.onClick(); }

private:
    enum class Fix { None, SwitchOn, Settings, TryAgain, Integrations, Download, Stop, SeeWhy, ChooseModel };
    struct Item {
        std::string id;
        std::optional<std::string> model;
    };

    static juce::String fixText(Fix fix);
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    integrations::ModelDownloads* downloads() const;
    bool showDownload();
    juce::PopupMenu menu();
    void addModels(juce::PopupMenu& menu, const integrations::Maker& m, bool chosen);
    void addItem(juce::PopupMenu& menu, const juce::String& text, Item item, bool ticked, bool enabled = true);
    void picked(int item);
    void pick(const std::string& id, const std::optional<std::string>& model);
    void refreshLists();
    void listedOne(const std::string& id);
    void check();
    void arrived(const integrations::State& state);
    void say(const juce::String& text, Fix fix, Standing standing);
    void fixIt();
    juce::String aboutNeeded(const juce::String& text) const;
    bool banner() const;
    juce::Colour dotColour() const;
    void resizeHeader();
    void openSettings();

    AssistantHost& host_;
    const integrations::Service service_;
    const int labelWidth_;
    integrations::Maker maker_, needed_;
    std::vector<Item> items_;
    std::shared_ptr<juce::ChangeBroadcaster> news_, downloadNews_;
    int finished_ = 0;
    Fix fixKind_ = Fix::None;
    Standing standing_ = Standing::Unknown;
    int checks_ = 0;
    bool header_ = false;
    juce::Label label_, state_, word_;
    SheetButton choice_{juce::String()}, fix_{juce::String()};
    IconButton gear_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MakerPicker)
};

}

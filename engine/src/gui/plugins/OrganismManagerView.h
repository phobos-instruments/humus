// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/packs/PackUpdates.h"
#include "gui/sheet/ListCard.h"
#include "gui/sheet/SheetButton.h"
#include "gui/style/IconButton.h"

namespace hum {

class OrganismManagerView : public juce::Component {
public:
    std::function<void()> onPacksChanged;

    OrganismManagerView();
    ~OrganismManagerView() override;

    void rebuildRows();
    int cardCount() const { return (int) cards_.size(); }
    const ListCard* cardForTest(int i) const;
    bool uninstallShownForTest(int i) const;
    void switchForTest(int i, bool on);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

private:
    class PackCard;

    void changed();
    void say(const juce::String& text) { status_.setText(text, juce::dontSendNotification); }
    void chooseAndInstall();
    void checkForUpdates();
    void onUpdatesFetched(std::vector<PackUpdate> ups, bool reached);
    void applyUpdate(PackUpdate u);
    void finishUpdate(const PackUpdate& u, juce::File tmp, bool downloaded);
    void uninstall(const std::string& id);

    juce::Label title_, intro_, status_;
    juce::Viewport viewport_;
    juce::Component list_;
    std::vector<std::unique_ptr<PackCard>> cards_;
    juce::TextButton installBtn_, checkBtn_;
    std::vector<PackUpdate> updates_;
    std::unique_ptr<juce::FileChooser> chooser_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OrganismManagerView)
};

}

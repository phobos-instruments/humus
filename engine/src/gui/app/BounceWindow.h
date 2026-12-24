// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/app/BounceReceipt.h"
#include "gui/app/BounceWants.h"
#include "gui/host/EngineHost.h"
#include "gui/sheet/SegmentedChoice.h"
#include "gui/sheet/SheetBanner.h"
#include "gui/sheet/SheetButton.h"
#include "gui/video/VisualPlanBuilder.h"

namespace hum {

inline constexpr int kQualitySteps = 4;
inline constexpr int kQualityCrf[kQualitySteps] = {28, 23, 19, 14};

class BounceWindow : public juce::Component {
public:
    static constexpr int kWidth = 600;
    static constexpr int kMargin = 16;
    static constexpr int kGap = 12;
    static constexpr int kCardInset = 14;
    static constexpr int kCardPad = 4;
    static constexpr int kBlockGap = 10;
    static constexpr int kRowH = 40;
    static constexpr int kControlH = 28;
    static constexpr int kLabelW = 150;
    static constexpr int kButtonH = 30;
    static constexpr int kButtonW = 112;

    std::function<void(const BounceWants&)> onBounce;
    std::function<void()> onCancel;

    explicit BounceWindow(BounceOffer offer);
    ~BounceWindow() override;

    BounceWants wants() const;
    void paint(juce::Graphics& g) override;
    void resized() override;

    receipt::Summary summaryForTest() const { return receipt::summarise(wants(), offer_.tempo); }
    bool canBounceForTest() const { return go_.isEnabled(); }
    void chooseRateForTest(int step);
    bool rateShowingForTest() const { return mp3_.isVisible(); }
    void chooseSoundForTest(const juce::String& extension);
    void tickForTest(bool sound, bool picture, bool notes);
    void nameForTest(const juce::String& name);
    juce::String stateForTest() const { return banner_.moodWordsForTest(); }
    juce::String aboutForTest() const { return banner_.aboutForTest(); }
    juce::String noteForTest(int row) const;
    bool pictureRowsShownForTest() const { return size_.isVisible(); }
    bool showsAllForTest() const;

private:
    struct Row {
        juce::Component* head;
        int card;
    };

    void refresh();
    void setUpRows();
    void setUpWhere();
    void sayState(const BounceWants& w);
    void pickFolder();
    int bannerHeight() const;
    int preferredHeight();
    std::vector<Row> shownRows();
    void layOutControls(const Row& row, juce::Rectangle<int> controls);
    void tick(juce::ToggleButton& b, bool live);
    void choice(juce::ComboBox& c, const juce::StringArray& items, int selected);
    void label(juce::Label& l, const juce::String& text);
    void note(juce::Label& l);
    void field(juce::TextEditor& e);

    BounceOffer offer_;
    SheetBanner banner_;
    SheetTick audio_, video_, midi_;
    juce::ComboBox sound_, mp3_, out_, size_, fps_, range_;
    SegmentedChoice quality_;
    juce::TextEditor bars_, folder_, name_;
    juce::Label audioNote_, videoNote_, midiNote_, pictureLabel_, qualityLabel_, rangeLabel_,
        barsLabel_, folderLabel_, nameLabel_, extension_;
    SheetButton choose_, stop_, go_;
    juce::File where_;
    std::vector<juce::Rectangle<int>> cards_;
    std::vector<juce::Rectangle<int>> rules_;
    std::unique_ptr<juce::FileChooser> chooser_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BounceWindow)
};

inline juce::String bounceStem(const juce::String& patchPath, juce::Time when) {
    const auto named = juce::File(patchPath).getFileNameWithoutExtension();
    return (named.isNotEmpty() ? named : juce::String("Untitled"))
           + when.formatted("_%Y%m%d-%H%M");
}

inline bool videoIsLive(EngineHost& host, const std::string& node, int depth = 0) {
    if (node.empty() || depth > 16) return true;
    if (dynamic_cast<CamPreviewSource*>(host.liveOrganism(node)) != nullptr) return true;
    bool fed = false;
    for (const auto& c : host.model().videoConnections)
        if (c.dst == node) {
            fed = true;
            if (!videoIsLive(host, c.src, depth + 1)) return false;
        }
    return fed;
}

inline BounceOffer bounceOffer(EngineHost& host) {
    BounceOffer offer;
    for (const auto& cm : host.model().organisms) {
        if (!isVideoOutputNode(host, cm.name)) continue;
        if (host.videoSourceInto(cm.name, 0).empty()) continue;
        if (videoIsLive(host, cm.name)) {
            offer.cameraOnly = true;
            continue;
        }
        offer.videoNodes.push_back(cm.name);
    }
    if (!offer.videoNodes.empty()) offer.cameraOnly = false;
    const auto master = host.masterOutputName();
    for (const auto& c : host.model().connections)
        if (c.dst == master) offer.hasSound = true;
    for (const auto& cm : host.model().organisms)
        for (const auto& ch : cm.pattern.channels)
            if (ch.type == "note-events") offer.hasNotes = true;
    offer.tempo = host.tempo();
    offer.songEndBeat = host.songEndBeat();
    return offer;
}

}

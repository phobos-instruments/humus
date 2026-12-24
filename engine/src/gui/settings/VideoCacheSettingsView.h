// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/style/LookAndFeel.h"
#include "gui/video/VideoThumbCache.h"
#include "gui/video/VideoThumbStore.h"
#include "gui/video/VideoTakeRecorder.h"
#include "gui/common/Localisation.h"
#include "gui/sheet/CardFlow.h"
#include "gui/sheet/SheetButton.h"
#include "gui/sheet/SheetCard.h"
#include "gui/sheet/TallPage.h"

namespace hum {

class VideoCacheSettingsView : public TallPage {
public:
    VideoCacheSettingsView() {
        title_.setText(tr("video-cache-settings.video", "Video"), juce::dontSendNotification);
        sheet::styleTitle(title_);
        addAndMakeVisible(title_);

        blurb_.setText(tr("video-cache-settings.video-clips-on-the-timeline",
           "Video clips on the timeline wear a strip of thumbnails, one frame per "
           "second of tape. They are read once and kept on disk so a tape you cut "
           "again opens with its strip already drawn."),
                       juce::dontSendNotification);
        sheet::styleNote(blurb_);
        blurb_.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(blurb_);

        sizeLabel_.setText(tr("video-cache-settings.keep-at-most", "Keep at most"), juce::dontSendNotification);
        sheet::styleLabel(sizeLabel_);
        addAndMakeVisible(sizeLabel_);

        for (const int mb : kSizes)
            sizeCombo_.addItem(mb == 0 ? juce::String(tr("video-cache-settings.nothing-decode-every-time", "Nothing (decode every time)"))
                                       : juce::String(mb) + " MB",
                               mb + 1);
        sizeCombo_.onChange = [this] {
            thumbstore::setBudgetMB(sizeCombo_.getSelectedId() - 1);
            thumbstore::prune();
            refresh();
        };
        addAndMakeVisible(sizeCombo_);

        clearBtn_.onClick = [this] {
            thumbstore::clear();
            VideoThumbCache::instance().forget();
            refresh();
        };
        addAndMakeVisible(clearBtn_);

        sheet::styleNote(usage_);
        usage_.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(usage_);

        takeLabel_.setText(tr("video-cache-settings.record-at", "Record video at"),
                           juce::dontSendNotification);
        sheet::styleLabel(takeLabel_);
        addAndMakeVisible(takeLabel_);
        for (const int h : videotake::kHeights)
            takeCombo_.addItem(juce::String(videotake::widthFor(h)) + " x " + juce::String(h), h);
        takeCombo_.onChange = [this] { videotake::setHeightSetting(takeCombo_.getSelectedId()); };
        addAndMakeVisible(takeCombo_);
        takeBlurb_.setText(tr("video-cache-settings.a-video-track-armed",
           "A video track armed to record writes whatever reaches its inlet as a compact "
           "video in the recordings folder, and the take lands on the timeline as a clip."),
                           juce::dontSendNotification);
        sheet::styleNote(takeBlurb_);
        takeBlurb_.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(takeBlurb_);
        refresh();
    }

    void refresh() {
        const int mb = thumbstore::budgetMB();
        int pick = kSizes[0];
        for (const int s : kSizes)
            if (s <= mb) pick = s;
        sizeCombo_.setSelectedId(pick + 1, juce::dontSendNotification);
        const auto used = thumbstore::bytesUsed();
        usage_.setText(used <= 0 ? juce::String(tr("video-cache-settings.nothing-stored-yet", "Nothing stored yet."))
                                 : tr("video-cache-settings.stored-in", "{size} stored in {path}",
                                      {{"size", juce::File::descriptionOfSizeInBytes(used)},
                                       {"path", thumbstore::dir().getFullPathName()}}),
                       juce::dontSendNotification);
        clearBtn_.setEnabled(used > 0);
        takeCombo_.setSelectedId(videotake::heightSetting(), juce::dontSendNotification);
        if (getWidth() > 0 && preferredHeight(getWidth()) != getHeight()) changedHeight();
    }

    int preferredHeight(int width) override { return arrange(width, false); }

    void resized() override { arrange(getWidth(), true); }

    void paint(juce::Graphics& g) override { shapes_.paint(g); }

    bool showsAllForTest() const { return sheet::showsAllIn(*this); }

private:
    int arrange(int width, bool apply) {
        sheet::CardFlow flow(width, apply, &shapes_);
        flow.title(title_, &blurb_);
        flow.open();
        flow.beside(sizeLabel_, sizeCombo_, kComboW, clearBtn_, clearBtn_.bestWidth());
        flow.rule();
        flow.note(usage_);
        flow.close();
        flow.open();
        flow.labelled(takeLabel_, takeCombo_, kComboW);
        flow.rule();
        flow.note(takeBlurb_);
        flow.close();
        return flow.end();
    }

    static constexpr int kSizes[] = {0, 64, 128, 256, 512, 1024, 2048};
    static constexpr int kComboW = 240;

    juce::Label title_, blurb_, sizeLabel_, usage_, takeLabel_, takeBlurb_;
    juce::ComboBox sizeCombo_, takeCombo_;
    SheetButton clearBtn_{tr("video-cache-settings.clear-now", "Clear now"), SheetButton::Weight::Framed};
    sheet::CardShapes shapes_;
};

}

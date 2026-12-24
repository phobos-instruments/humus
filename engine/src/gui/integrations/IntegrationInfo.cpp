// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationInfo.h"

#include <algorithm>
#include <utility>

#include "gui/common/Localisation.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr int kPad = IntegrationFactSheet::kPad;
constexpr int kRowGap = 8;
constexpr int kSectionGap = 14;
constexpr int kFooterH = 44;
constexpr int kButtonH = 26;
constexpr int kButtonW = 100;
constexpr int kWideButtonW = 132;
constexpr int kReadMeColumn = 560;

}

IntegrationInfo::IntegrationInfo(Mode mode, Summary summary) 
    : mode_(mode), summary_(std::move(summary)),
      facts_(summary_, mode == Mode::Info && !summary_.readMe.empty() ? tr("integrations.info-details", "Details") : summary_.name,
             mode == Mode::Info) {
    facts_.permissions().onChoice = [this](const std::string& permission, bool allowed) {
        if (onPermission) onPermission(permission, allowed);
    };
    if (!summary_.readMe.empty()) {
        readMe_ = std::make_unique<GuideBody>(juce::String::fromUTF8(summary_.readMe.c_str()), help_detail::Dialect::Page);
        sheet_.addAndMakeVisible(*readMe_);
    }
    sheet_.addAndMakeVisible(facts_);
    viewport_.setViewedComponent(&sheet_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);
    const bool hasFiles = summary_.folder != juce::File() && summary_.folder.isDirectory();
    showFiles_.setButtonText(tr("integrations.info-show-files", "Show files"));
    showFiles_.setTooltip(tr("integrations.info-show-files-tip", "Opens the folder holding its files, so you can read them."));
    showFiles_.onClick = [this] { summary_.folder.revealToUser(); };
    if (hasFiles) addAndMakeVisible(showFiles_);
    copy_.setButtonText(tr("integrations.info-copy-fingerprint", "Copy fingerprint"));
    copy_.onClick = [this] { juce::SystemClipboard::copyTextToClipboard(summary_.fingerprint); };
    if (mode_ == Mode::Info && summary_.fingerprint.isNotEmpty()) addAndMakeVisible(copy_);
    primary_.setButtonText(summary_.replacesChanges ? tr("integrations.info-replace-mine", "Replace my changes")
                                                    : tr("integrations.info-install", "Install"));
    primary_.onClick = [this] {
        if (onInstall) onInstall();
    };
    if (mode_ == Mode::Install) addAndMakeVisible(primary_);
    close_.setButtonText(mode_ == Mode::Info              ? tr("integrations.info-close", "Close")
                         : summary_.replacesChanges ? tr("integrations.info-keep-mine", "Keep mine")
                                                    : tr("integrations.info-cancel", "Cancel"));
    close_.onClick = [this] {
        if (onClose) onClose();
    };
    addAndMakeVisible(close_);
    restore_.setButtonText(tr("integrations.info-restore", "Restore original"));
    restore_.setTooltip(tr("integrations.info-restore-tip", "Puts its files back as they were installed, undoing your changes."));
    restore_.onClick = [this] {
        if (onRestore) onRestore();
    };
    if (mode_ == Mode::Info && summary_.canRestore) addAndMakeVisible(restore_);
    const int width = readMe_ != nullptr ? kReadMeWidth : kWidth;
    setSize(width, std::min(layOutSheet(width), kMostHeight) + footerHeight());
}

int IntegrationInfo::footerHeight() const { return restore_.isVisible() ? 2 * kFooterH - kSectionGap : kFooterH; }

int IntegrationInfo::layOutSheet(int width) {
    const int factsW = readMe_ != nullptr ? std::min(width, kReadMeColumn + 2 * kPad) : width;
    const int factsH = facts_.layoutTo(factsW);
    int readMeH = 0;
    if (readMe_ != nullptr) {
        readMe_->layoutTo(width, 0);
        readMeH = readMe_->getHeight() + kSectionGap;
    }
    const bool readMeFirst = mode_ == Mode::Info;
    facts_.setTopLeftPosition((width - factsW) / 2, readMeFirst ? readMeH : 0);
    if (readMe_ != nullptr) readMe_->setTopLeftPosition(0, readMeFirst ? kPad / 2 : factsH + kPad / 2);
    sheet_.divider = readMe_ == nullptr ? juce::Rectangle<int>()
                                        : juce::Rectangle<int>(facts_.getX() + kPad, readMeFirst ? facts_.getY() : factsH, factsW - 2 * kPad, 1);
    sheet_.setSize(width, factsH + readMeH);
    return sheet_.getHeight();
}

void IntegrationInfo::Sheet::paint(juce::Graphics& g) {
    g.setColour(Palette::border);
    g.fillRect(divider);
}

void IntegrationInfo::paint(juce::Graphics& g) {
    g.fillAll(Palette::background);
    if (sheet_.getHeight() <= viewport_.getHeight()) return;
    g.setColour(Palette::border);
    g.fillRect(0, viewport_.getBottom(), getWidth(), 1);
}

void IntegrationInfo::resized() {
    auto area = getLocalBounds();
    auto footers = area.removeFromBottom(footerHeight());
    viewport_.setBounds(area);
    if (layOutSheet(area.getWidth()) > area.getHeight()) layOutSheet(area.getWidth() - viewport_.getScrollBarThickness());
    auto footer = footers.removeFromBottom(kFooterH).reduced(kPad, (kFooterH - kButtonH) / 2);
    auto edits = footers.reduced(kPad, 0).withSizeKeepingCentre(footers.getWidth() - 2 * kPad, kButtonH);
    if (restore_.isVisible()) restore_.setBounds(edits.removeFromLeft(kWideButtonW));
    for (auto* b : {&primary_, &close_}) {
        if (!b->isVisible()) continue;
        b->setBounds(footer.removeFromRight(std::max(kButtonW, b->getBestWidthForHeight(kButtonH))));
        footer.removeFromRight(kRowGap);
    }
    for (auto* b : {&showFiles_, &copy_}) {
        if (!b->isVisible()) continue;
        b->setBounds(footer.removeFromLeft(kWideButtonW));
        footer.removeFromLeft(kRowGap);
    }
}

}

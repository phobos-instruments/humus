// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <thread>
#include <functional>
#include <memory>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/app/AppPaths.h"
#include "core/packs/ClassString.h"
#include "core/plugins/PluginHost.h"
#include "core/plugins/PluginListStore.h"
#include "core/plugins/PluginScanner.h"
#include "gui/app/AppSettings.h"
#include "gui/style/LookAndFeel.h"
#include "gui/plugins/PluginBridgePolicy.h"
#include "gui/plugins/PluginQuarantine.h"
#include "gui/common/Localisation.h"
#include "gui/sheet/CardFlow.h"
#include "gui/sheet/SheetButton.h"
#include "gui/sheet/SheetCard.h"

namespace hum {

class PluginManagerView : public juce::Component,
                          private juce::ListBoxModel,
                          private juce::Timer {
public:
    std::function<void()> onPluginsChanged;

    PluginManagerView() {
        title_.setText(tr("settings-category.plugins", "Plugins"), juce::dontSendNotification);
        sheet::styleTitle(title_);
        addAndMakeVisible(title_);
        about_.setText(tr("plugin-manager.about", "Plug-ins Humus can open as boxes. It looks in this computer's usual folders and in any folder you add."),
                       juce::dontSendNotification);
        sheet::styleNote(about_);
        about_.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(about_);

        pathsHead_.setText(tr("plugin-manager.extra-folders", "Extra folders"), juce::dontSendNotification);
        sheet::styleHead(pathsHead_);
        addAndMakeVisible(pathsHead_);
        pathsNote_.setText(tr("plugin-manager.one-folder-per-line", "One folder per line. The usual folders are always searched."),
                           juce::dontSendNotification);
        sheet::styleNote(pathsNote_);
        pathsNote_.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(pathsNote_);

        sheet::styleField(paths_);
        paths_.setJustification(juce::Justification::topLeft);
        paths_.setMultiLine(true);
        paths_.setReturnKeyStartsNewLine(true);
        paths_.setText(AppSettings::instance().getString("plugins.searchPaths"),
                       juce::dontSendNotification);
        addAndMakeVisible(paths_);

        scanBtn_.setTooltip(tr("plugin-manager.scan-tooltip",
                               "Finds the plugins added, changed or removed since the last scan. Alt-click to scan every plugin again"));
        scanBtn_.onClick = [this] { startScan(juce::ModifierKeys::currentModifiers.isAltDown()); };
        addAndMakeVisible(scanBtn_);

        sheet::styleNote(status_);
        status_.getProperties().set("mayClip", true);
        addAndMakeVisible(status_);

        sandbox_.setToggleState(bridgePolicy::sandboxEnabled(), juce::dontSendNotification);
#if JUCE_LINUX
        sandbox_.setButtonText(tr("plugin-manager.run-plugins-in-separate-processes", "Run plugins in separate processes (recommended)"));
        sandbox_.onClick = [this] {
            bridgePolicy::setSandboxEnabled(sandbox_.getToggleState());
            list_.updateContent();
        };
#else
        sandbox_.setButtonText(tr("plugin-manager.run-plugins-in-separate-processes-2", "Run plugins in separate processes (Linux only)"));
        sandbox_.setEnabled(false);
#endif
        addAndMakeVisible(sandbox_);

        sheet::styleHead(listHead_);
        addAndMakeVisible(listHead_);
        empty_.setText(tr("plugin-manager.none-found", "None found yet. Press Scan for plugins to look for them."),
                       juce::dontSendNotification);
        sheet::styleNote(empty_);
        empty_.setJustificationType(juce::Justification::centred);
        addChildComponent(empty_);
        list_.setModel(this);
        list_.setRowHeight(kListRowH);
        list_.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        addAndMakeVisible(list_);
        rebuildRows();

        quarantineBtn_.onClick = [this] { quarantine::clear(); refreshQuarantineBtn(); };
        addAndMakeVisible(quarantineBtn_);
        refreshQuarantineBtn();

        setSize(kInitialW, kInitialH);
    }

    void resized() override {
        sheet::CardFlow flow(getWidth(), true, &shapes_);
        flow.title(title_, &about_);
        flow.open();
        flow.head(pathsHead_);
        flow.wide(paths_, kPathsH);
        flow.note(pathsNote_);
        flow.rule();
        auto row = flow.take(sheet::kRowH).withSizeKeepingCentre(flow.inner(), sheet::kControlH);
        scanBtn_.setBounds(row.removeFromLeft(scanBtn_.bestWidth()));
        row.removeFromLeft(kGap);
        if (quarantineBtn_.isVisible()) {
            quarantineBtn_.setBounds(row.removeFromRight(quarantineBtn_.bestWidth()));
            row.removeFromRight(kGap);
        }
        status_.setBounds(row);
        flow.rule();
        sandbox_.setBounds(flow.take(sheet::kRowH).withSizeKeepingCentre(flow.inner(), sheet::kControlH));
        flow.close();
        flow.open();
        flow.head(listHead_);
        flow.rule();
        const int left = getHeight() - flow.y() - sheet::kCardPad - sheet::kPageMargin;
        const auto list = flow.take(std::max(kLeastListH, left));
        list_.setBounds(list);
        empty_.setBounds(list.withHeight(std::min(list.getHeight(), kEmptyH)));
        flow.close();
    }

    void paint(juce::Graphics& g) override { shapes_.paint(g); }

    void lookAndFeelChanged() override {
        sheet::recolour(*this);
        repaint();
    }

    bool showsAllForTest() const { return sheet::showsAllIn(*this); }
    bool emptyShownForTest() const { return empty_.isVisible(); }
    juce::String foundForTest() const { return listHead_.getText(); }

private:
    static constexpr int kInitialW = 560;
    static constexpr int kInitialH = 460;
    static constexpr int kListRowH = 30;
    static constexpr int kPathsH = 64;
    static constexpr int kGap = 10;
    static constexpr int kLeastListH = 120;
    static constexpr int kEmptyH = 60;
    static constexpr int kToggleW = 150;

    struct Row : juce::Component {
        SheetTick toggle{tr("plugin-manager.separate-process", "separate process")};
        juce::String label;
        Row() { addAndMakeVisible(toggle); }
        void resized() override { toggle.setBounds(getWidth() - kToggleW, 0, kToggleW, getHeight()); }
        void paint(juce::Graphics& g) override {
            g.setColour(Palette::text);
            g.setFont(juce::FontOptions(sheet::kLabelFont));
            g.drawText(label, 0, 0, getWidth() - kToggleW - kGap, getHeight(), juce::Justification::centredLeft, true);
            sheet::paintRule(g, {0, getHeight() - 1, getWidth(), 1});
        }
    };

    int getNumRows() override { return (int) rows_.size(); }
    void paintListBoxItem(int, juce::Graphics&, int, int, bool) override {}

    juce::Component* refreshComponentForRow(int row, bool, juce::Component* existing) override {
        std::unique_ptr<Row> r(dynamic_cast<Row*>(existing));
        if (row < 0 || row >= (int) rows_.size()) { return nullptr; }
        if (r == nullptr) r = std::make_unique<Row>();
        const auto& d = rows_[(size_t) row];
        r->label = d.isInstrument
            ? tr("plugin-manager.row-instrument", "{name}  -  {format}  (instrument)",
                 {{"name", d.name}, {"format", d.pluginFormatName}})
            : d.name + "  -  " + d.pluginFormatName;
        const auto raw = PluginHost::classRawFor(d);
        const bool master = bridgePolicy::sandboxEnabled();
        r->toggle.setEnabled(master);
        r->toggle.setToggleState(master && !bridgePolicy::isInProcess(raw), juce::dontSendNotification);
        r->toggle.onClick = [raw, p = &r->toggle] {
            bridgePolicy::setInProcess(raw, !p->getToggleState());
        };
        r->repaint();
        return r.release();
    }

    static juce::StringArray savedSkips() {
        juce::StringArray skip;
        skip.addLines(AppSettings::instance().getString("plugins.scanSkip", ""));
        skip.removeEmptyStrings();
        return skip;
    }

    void startScan(bool everything) {
        AppSettings::instance().set("plugins.searchPaths", paths_.getText());
        juce::StringArray extra;
        extra.addLines(paths_.getText());
        extra.removeEmptyStrings(true);
        const auto pedal = appDataDir().getChildFile("plugin-scan-pedal.txt");
        pedal.getParentDirectory().createDirectory();
        scanner_ = std::make_unique<PluginScanner>(PluginHost::instance());
        scanner_->setSubprocessExe(juce::File::getSpecialLocation(juce::File::currentExecutableFile));
        scanner_->start(extra, pedal);
        scanner_->dropVanished();
        if (!everything) scanner_->skipKnownFiles(savedSkips());
        scanningEverything_ = everything;
        scanBtn_.setEnabled(false);
        if (scanner_->remaining() == 0) {
            finishScan();
            return;
        }
        scanner_->beginAsync(juce::jlimit(2, 6, (int) std::thread::hardware_concurrency() / 2));
        startTimerHz(30);
    }

    void timerCallback() override {
        if (!scanner_) { stopTimer(); return; }
        juce::String current;
        if (scanner_->pumpAsync(current)) {
            status_.setText(tr("plugin-manager.scanning", "Scanning: {name}", {{"name", current}}), juce::dontSendNotification);
            return;
        }
        stopTimer();
        finishScan();
    }

    void finishScan() {
        scanBtn_.setEnabled(true);
        const auto failedCount = scanner_->failed().size();
        pluginListStore::save(PluginHost::instance().knownListToXml());
        auto skip = scanningEverything_ ? juce::StringArray() : savedSkips();
        for (const auto& f : scanner_->failed()) skip.addIfNotAlreadyThere(f);
        AppSettings::instance().set("plugins.scanSkip", skip.joinIntoString("\n"));
        const auto found = trn("plugin-manager.scan-complete", "Scan complete - {n} plugin", "Scan complete - {n} plugins",
                               PluginHost::instance().knownPlugins().getNumTypes());
        status_.setText(failedCount > 0 ? trn("plugin-manager.scan-failed", "{found} ({n} failed)", "{found} ({n} failed)",
                                              (int) failedCount, {{"found", found}})
                                        : found,
                        juce::dontSendNotification);
        rebuildRows();
        scanner_.reset();
        if (onPluginsChanged) onPluginsChanged();
    }

    void rebuildRows() {
        rows_ = PluginHost::instance().knownPlugins().getTypes();
        listHead_.setText(rows_.isEmpty() ? tr("plugin-manager.found-none", "Found")
                                          : trn("plugin-manager.found", "{n} found", "{n} found", rows_.size()),
                          juce::dontSendNotification);
        empty_.setVisible(rows_.isEmpty());
        list_.updateContent();
        list_.repaint();
    }

    void refreshQuarantineBtn() {
        const int n = quarantine::list().size();
        quarantineBtn_.setButtonText(tr("plugin-manager.clear-ui-quarantine", "Clear UI quarantine (") + juce::String(n) + ")");
        quarantineBtn_.setVisible(n > 0);
        resized();
    }

    juce::Label title_, about_, pathsHead_, pathsNote_, status_, listHead_, empty_;
    juce::TextEditor paths_;
    SheetButton scanBtn_{tr("plugin-manager.scan-for-plugins", "Scan for plugins"), SheetButton::Weight::Framed};
    SheetButton quarantineBtn_{{}, SheetButton::Weight::Framed};
    SheetTick sandbox_{{}};
    sheet::CardShapes shapes_;
    juce::ListBox list_;
    juce::Array<juce::PluginDescription> rows_;
    std::unique_ptr<PluginScanner> scanner_;
    bool scanningEverything_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginManagerView)
};

}

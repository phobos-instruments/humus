// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/MainComponent.h"
#include "gui/common/Dialogs.h"
#include "gui/properties/PropertiesPane.h"
#include "gui/app/SetupWizard.h"
#include "gui/properties/MetapadView.h"
#include "gui/app/FreeWindow.h"

#include "core/packs/PackRegistry.h"
#include "gui/app/AppSettings.h"
#include "gui/assistant/AssistantPane.h"
#include "gui/app/DocSwitcherView.h"
#include "gui/help/HelpBrowser.h"
#include "gui/app/NotesView.h"
#include "gui/properties/ParameterControlView.h"
#include "gui/settings/SettingsComponent.h"
#include "gui/common/Localisation.h"

namespace hum {

void MainComponent::buildWorkspaceRail() {
    IconButton* paneButtons[] = {&viewOrganisms_, &viewPatcher_, &viewProperties_, &viewAutomation_};
    IconButton* windowButtons[] = {&viewMetapad_, &viewParamControl_, &viewNotes_,
                                   &viewDocSwitcher_, &viewHelp_, &viewLibrary_};
    for (auto* b : paneButtons) b->setRail(IconButton::Rail::Pane);
    for (auto* b : windowButtons) b->setRail(IconButton::Rail::Window);
    viewPatcher_.setGlyph(IconGlyph::DockCentre);
    viewProperties_.setGlyph(IconGlyph::DockRight);
    viewAutomation_.setGlyph(IconGlyph::DockBottom);
    for (auto* b : paneButtons) {
        addAndMakeVisible(*b);
        b->setClickingTogglesState(true);
    }
    for (auto* b : windowButtons) {
        addAndMakeVisible(*b);
        b->setClickingTogglesState(true);
    }
    settingsBtn_.setRail(IconButton::Rail::Window);
    addAndMakeVisible(settingsBtn_);
    settingsBtn_.onClick = [this] { openSettings(); };
    viewPatcher_.setToggleState(true, juce::dontSendNotification);
    viewProperties_.setToggleState(true, juce::dontSendNotification);
    viewAutomation_.setToggleState(true, juce::dontSendNotification);
    viewPatcher_.onClick = [this] { updateDock(); persistDock(); };
    viewProperties_.onClick = [this] { updateDock(); persistDock(); };
    viewAutomation_.onClick = [this] { updateDock(); persistDock(); };
    viewOrganisms_.onClick = [this] {
        if (viewOrganisms_.getToggleState() && !left_.floated) viewPatcher_.setToggleState(true, juce::dontSendNotification);
        updateDock();
        persistDock();
    };
    viewMetapad_.onClick = [this] { toggleMetapad(); };
    viewParamControl_.onClick = [this] {
        if (viewParamControl_.getToggleState()) openParameterControl();
        else paramControlWindow_.reset();
    };
    viewNotes_.onClick = [this] {
        if (viewNotes_.getToggleState()) openNotes();
        else notesWindow_.reset();
    };
    viewHelp_.onClick = [this] {
        if (viewHelp_.getToggleState()) openHelpBrowser();
        else helpWindow_.reset();
    };
    viewLibrary_.onClick = [this] {
        if (viewLibrary_.getToggleState()) browseLibrary();
        else libraryWindow_.reset();
    };
    viewDocSwitcher_.onClick = [this] {
        if (viewDocSwitcher_.getToggleState()) openDocSwitcher();
        else docSwitcherWindow_.reset();
    };
}

namespace {
constexpr int kSettingsMaxSide = 4096;
juce::Point<int> settingsSizeThisSession;
}

std::unique_ptr<juce::Component> MainComponent::makeSettingsContent(int category) {
    auto content = std::make_unique<SettingsComponent>([this] { refreshAppearance(); }, &host_);
    if (settingsSizeThisSession.x >= SettingsComponent::kMinWidth && settingsSizeThisSession.y >= SettingsComponent::kMinHeight)
        content->setSize(settingsSizeThisSession.x, settingsSizeThisSession.y);
    content->onSized = [](int w, int h) { settingsSizeThisSession = {w, h}; };
    content->onPacksChanged = [this] {
        juce::StringArray disabled;
        for (const auto& pack : PackRegistry::instance().packs())
            if (!pack.enabled) disabled.add(pack.manifest.id);
        AppSettings::instance().set("packs.disabled", disabled.joinIntoString(","));
        host_.applyPackChanges();
    };
    content->onPluginsChanged = [] {};
    content->onLanguageChanged = [safe = juce::Component::SafePointer<MainComponent>(this)] {
        juce::MessageManager::callAsync([safe] {
            if (safe != nullptr) safe->changeLanguage();
        });
    };
    if (category >= 0) content->selectCategory(category);
    return content;
}

void MainComponent::openSettings(int category) {
    if (wizard_) {
        wizard_->toFront(true);
        return;
    }
    if (settingsWindow_ != nullptr) {
        if (category >= 0)
            if (auto* sc = dynamic_cast<SettingsComponent*>(settingsWindow_->getContentComponent()))
                sc->selectCategory(category);
        settingsWindow_->toFront(true);
        return;
    }
    juce::DialogWindow::LaunchOptions o;
    o.content.setOwned(makeSettingsContent(category).release());
    o.dialogTitle = tr("main.settings", "Settings");
    o.dialogBackgroundColour = Palette::background;
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = true;
    settingsWindow_ = dialogs::launch(o, this);
    if (settingsWindow_ != nullptr)
        settingsWindow_->setResizeLimits(SettingsComponent::kMinWidth, SettingsComponent::kMinHeight, kSettingsMaxSide, kSettingsMaxSide);
}

void MainComponent::wireGlobalKeys(FreeWindow& w) {
    w.onUnhandledKey = [this](const juce::KeyPress& k) { return keyPressed(k); };
    w.onUnhandledKeyState = [this](bool down) { return keyStateChanged(down); };
}

void MainComponent::openParameterControl(const std::string& organism,
                                         const std::string& param) {
    if (!paramControlWindow_) {
        paramControlWindow_ = std::make_unique<FreeWindow>(tr("main-windows.parameter-control", "Parameter Control"),
                                                           new ParameterControlView(host_));
        paramControlWindow_->onClose = [this] { paramControlWindow_.reset(); };
        wireGlobalKeys(*paramControlWindow_);
    }
    paramControlWindow_->setVisible(true);
    paramControlWindow_->toFront(true);
    if (!organism.empty())
        if (auto* v = dynamic_cast<ParameterControlView*>(paramControlWindow_->getContentComponent()))
            v->selectParam(organism, param);
}

void MainComponent::openHelpBrowser() {
    if (!helpWindow_) {
        auto* browser = new HelpBrowser();
        if (const auto& sel = canvas_->selected(); !sel.empty())
            if (const auto* cm = host_.model().byName(sel)) browser->showClass(cm->displayClass);
        helpWindow_ = std::make_unique<FreeWindow>(tr("main-windows.help", "Help"), browser);
        helpWindow_->onClose = [this] { helpWindow_.reset(); };
        wireGlobalKeys(*helpWindow_);
    }
    helpWindow_->setVisible(true);
    helpWindow_->toFront(true);
}

void MainComponent::openNotes() {
    if (!notesWindow_) {
        notesWindow_ = std::make_unique<FreeWindow>(tr("main-windows.notes", "Notes"), new NotesView(host_));
        notesWindow_->onClose = [this] { notesWindow_.reset(); };
        wireGlobalKeys(*notesWindow_);
    }
    notesWindow_->setVisible(true);
    notesWindow_->toFront(true);
}

void MainComponent::openDocSwitcher() {
    if (!docSwitcherWindow_) {
        DocSwitcherView::Actions a;
        a.openDocument = [this](const juce::File& f) {
            confirmDiscardThenRun([this, f] { openFileAt(f); });
        };
        a.currentPath = [this] { return currentFile_; };
        docSwitcherWindow_ = std::make_unique<FreeWindow>(tr("main-windows.document-switcher", "Document Switcher"),
                                                          new DocSwitcherView(std::move(a)));
        docSwitcherWindow_->onClose = [this] { docSwitcherWindow_.reset(); };
        wireGlobalKeys(*docSwitcherWindow_);
    }
    docSwitcherWindow_->setVisible(true);
    docSwitcherWindow_->toFront(true);
}

void MainComponent::openAudioSettings() { openSettings(SettingsComponent::kAudio); }

void MainComponent::openAssistant() {
    if (!assistantWin_) {
        assistantWin_ = std::make_unique<AssistantWindow>(host_, [this] {
            refreshAfterOutsideEdit();
            notify(tr("main-windows.assistant-edited-the-patch-one", "Assistant edited the patch (one undo step)"));
        }, [this](std::unique_ptr<juce::Component> card) { cards::present(host_, std::move(card)); },
           [this] { openSettings(SettingsComponent::kIntegrations); });
    }
    assistantWin_->setVisible(true);
    assistantWin_->toFront(true);
}

void MainComponent::toggleMetapad() {
    if (viewMetapad_.getToggleState()) {
        if (!metaWindow_) {
            metaWindow_ = std::make_unique<MetapadWindow>(host_);
            metaWindow_->onClose = [this] {
                viewMetapad_.setToggleState(false, juce::dontSendNotification);
                metaWindow_.reset();
            };
            wireGlobalKeys(*metaWindow_);
        }
        metaWindow_->setVisible(true);
        metaWindow_->toFront(true);
    } else {
        metaWindow_.reset();
    }
}

}

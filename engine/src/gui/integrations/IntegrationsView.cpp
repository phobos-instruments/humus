// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationsView.h"

#include "gui/app/FreeWindow.h"
#include "gui/common/Dialogs.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/CommandCalls.h"
#include "gui/integrations/IntegrationEdits.h"
#include "gui/integrations/IntegrationInfo.h"
#include "gui/integrations/IntegrationOffers.h"
#include "gui/integrations/IntegrationPackage.h"
#include "gui/integrations/IntegrationReadMe.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationsStore.h"
#include "gui/sheet/CardFlow.h"
#include "gui/sheet/SheetCard.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr int kBottom = 8;
constexpr int kFooterH = 38;
constexpr int kInstallW = 140;
constexpr int kFolderW = 110;
constexpr int kOffersW = 110;
constexpr float kSmallFont = 11.5f;

}

IntegrationsView::IntegrationsView(CommandCalls* calls) : calls_(calls) {
    if (calls_ != nullptr) news_ = calls_->settingsChanges();
    if (news_ != nullptr) news_->addChangeListener(this);
    title_.setText(tr("integrations.title", "Integrations"), juce::dontSendNotification);
    addAndMakeVisible(title_);
    intro_.setText(tr("integrations.intro",
                      "Integrations connect Humus to programs you install yourself. Their programs run with your access "
                      "to your files, so install only ones you trust. Humus never downloads them, and a new one stays "
                      "off until you switch it on."),
                   juce::dontSendNotification);
    sheet::stylePageHead(title_, intro_);
    addAndMakeVisible(intro_);
    viewport_.setViewedComponent(&list_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);
    installBtn_.setButtonText(tr("integrations.install", "Install from file..."));
    installBtn_.onClick = [this] { chooseAndInstall(); };
    addAndMakeVisible(installBtn_);
    folderBtn_.setButtonText(tr("integrations.show-folder", "Show folder"));
    folderBtn_.onClick = [] {
        IntegrationsStore::folder().createDirectory();
        IntegrationsStore::folder().revealToUser();
    };
    addAndMakeVisible(folderBtn_);
    offersBtn_.setButtonText(tr("integrations.get-more", "Get more..."));
    offersBtn_.onClick = [this] { showOffers(); };
    addAndMakeVisible(offersBtn_);
    status_.setColour(juce::Label::textColourId, Palette::textDim);
    status_.setFont(juce::FontOptions(kSmallFont));
    status_.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(status_);
    answers_.onChosen = [safe = SafePointer<IntegrationsView>(this)] {
        juce::MessageManager::callAsync([safe] { if (safe) safe->refresh(); });
    };
    addAndMakeVisible(answers_);
    refresh();
}

IntegrationsView::~IntegrationsView() {
    if (news_ != nullptr) news_->removeChangeListener(this);
}

void IntegrationsView::refresh() {
    IntegrationsStore::load();
    rows_.clear();
    const auto folders = IntegrationsStore::programFolders();
    bool anyInstalled = false;
    for (auto& installed : IntegrationsStore::listed()) {
        const auto id = installed.manifest.id;
        anyInstalled = anyInstalled || !installed.builtIn;
        auto row = std::make_unique<IntegrationRow>(std::move(installed), folders);
        row->onChanged = [safe = SafePointer<IntegrationsView>(this)] {
            juce::MessageManager::callAsync([safe] { if (safe) safe->refresh(); });
        };
        row->onRemove = [this](const std::string& id) { askToRemove(id); };
        row->onSwitched = [this](const std::string& id, bool on) {
            if (calls_ != nullptr) calls_->switched(id, on);
        };
        row->onInfo = [this](const std::string& id) { showInfo(id); };
        if (calls_ != nullptr) {
            row->offerSettings([this](const std::string& id) { calls_->openSettings(id, {}); });
            row->runBy(calls_->builtIn(id), isVisible() ? IntegrationRow::Ask::Now : IntegrationRow::Ask::Later);
        }
        row->onStatus = [this] { resized(); };
        list_.addAndMakeVisible(*row);
        rows_.push_back(std::move(row));
    }
    if (rows_.empty()) say(tr("integrations.none", "No integrations yet."));
    else if (!anyInstalled) say(tr("integrations.only-built-in", "Only the built-in ones so far."));
    answers_.rebuild();
    if (auto* offers = offersForTest()) offers->setInstalled(installedVersions());
    resized();
    repaint();
}

std::map<std::string, std::string> IntegrationsView::installedVersions() {
    std::map<std::string, std::string> versions;
    for (const auto& installed : IntegrationsStore::listed())
        if (!installed.builtIn) versions[installed.manifest.id] = installed.manifest.version;
    return versions;
}

void IntegrationsView::showOffers() {
    if (offers_ != nullptr) {
        clickableAboveAnyModal(*offers_);
        offers_->toFront(true);
        return;
    }
    auto* offers = new IntegrationOffers(installedVersions());
    offers->onReadMe = [this](const juce::String& name, const std::string& markdown) { showReadMe(name, markdown); };
    offers_ = std::make_unique<FreeWindow>(tr("integrations.offers-window", "Integrations on humus.art"), offers);
    offers_->onClose = [safe = SafePointer<IntegrationsView>(this)] {
        juce::MessageManager::callAsync([safe] { if (safe) safe->offers_.reset(); });
    };
    clickableAboveAnyModal(*offers_);
    offers->ask();
}

IntegrationOffers* IntegrationsView::offersForTest() const {
    return offers_ == nullptr ? nullptr : dynamic_cast<IntegrationOffers*>(offers_->getContentComponent());
}

int IntegrationsView::answerChoicesForTest(Service service) const { return answers_.choicesForTest(service); }

void IntegrationsView::askToRemove(const std::string& id) {
    Installed installed;
    const auto name = IntegrationsStore::installed(id, installed) ? juce::String(installed.manifest.name) : juce::String(id);
    removeQuestion_ = tr("integrations.uninstall-question",
                         "{name} and every file in its folder will be deleted from this computer. A program you installed "
                         "for it, such as Python, stays.",
                         {{"name", name}});
    dialogs::okCancel(juce::MessageBoxIconType::WarningIcon,
                      tr("integrations.uninstall-title", "Uninstall {name}?", {{"name", name}}), removeQuestion_,
                      tr("integrations.uninstall", "Uninstall"), tr("integrations.uninstall-cancel", "Cancel"), this,
                      juce::ModalCallbackFunction::create([safe = SafePointer<IntegrationsView>(this), id](int ok) {
                          if (ok != 0 && safe != nullptr) safe->remove(id);
                      }));
}

void IntegrationsView::remove(const std::string& id) {
    Installed installed;
    const auto name = IntegrationsStore::installed(id, installed) ? juce::String(installed.manifest.name) : juce::String(id);
    if (calls_ != nullptr) calls_->removed(id);
    std::string error;
    if (IntegrationsStore::uninstall(id, error)) say(tr("integrations.uninstalled", "Uninstalled {name}", {{"name", name}}));
    else say(tr("integrations.uninstall-failed", "Could not uninstall {name}: {reason}",
                {{"name", name}, {"reason", juce::String(error)}}));
    juce::MessageManager::callAsync([safe = SafePointer<IntegrationsView>(this)] { if (safe) safe->refresh(); });
}

void IntegrationsView::chooseAndInstall() {
    chooser_ = std::make_unique<juce::FileChooser>(tr("integrations.install-title", "Install an integration"), juce::File(),
                                                   "*.zip");
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this](const juce::FileChooser& fc) {
                              if (const auto f = fc.getResult(); f.existsAsFile()) installFile(f);
                          });
}

void IntegrationsView::installFile(const juce::File& zip) {
    closeConfirmation();
    package_ = std::make_unique<IntegrationPackage>(zip);
    if (!package_->ok()) {
        say(tr("integrations.install-failed", "Could not install {file}: {reason}",
               {{"file", zip.getFileName()}, {"reason", juce::String(package_->error())}}));
        package_.reset();
        return;
    }
    auto* info = new IntegrationInfo(IntegrationInfo::Mode::Install, summaryForInstall(*package_));
    info->onInstall = [safe = SafePointer<IntegrationsView>(this)] { juce::MessageManager::callAsync([safe] { if (safe) safe->confirmInstall(); }); };
    info->onClose = [safe = SafePointer<IntegrationsView>(this)] { juce::MessageManager::callAsync([safe] { if (safe) safe->closeConfirmation(); }); };
    const auto title = tr("integrations.install-window", "Install {name}?", {{"name", juce::String(package_->contents().manifest.name)}});
    confirmation_ = std::make_unique<FreeWindow>(title, info);
    confirmation_->onClose = info->onClose;
    clickableAboveAnyModal(*confirmation_);
}

void IntegrationsView::confirmInstall() {
    if (package_ == nullptr) return;
    std::string id, error;
    const auto file = package_->source().getFileName();
    const bool ok = package_->install(id, error);
    closeConfirmation();
    refresh();
    if (ok) say(tr("integrations.installed", "Installed {name}. Check its program, then switch it on.", {{"name", juce::String(id)}}));
    else say(tr("integrations.install-failed", "Could not install {file}: {reason}", {{"file", file}, {"reason", juce::String(error)}}));
}

void IntegrationsView::closeConfirmation() {
    confirmation_.reset();
    package_.reset();
}

void IntegrationsView::showInfo(const std::string& id) {
    if (const auto it = infos_.find(id); it != infos_.end()) {
        clickableAboveAnyModal(*it->second);
        it->second->toFront(true);
        return;
    }
    Installed installed;
    if (!IntegrationsStore::installed(id, installed)) return;
    auto* info = new IntegrationInfo(IntegrationInfo::Mode::Info, summaryForInfo(installed));
    info->onClose = [safe = SafePointer<IntegrationsView>(this), id] {
        juce::MessageManager::callAsync([safe, id] { if (safe) safe->infos_.erase(id); });
    };
    info->onPermission = [id, asked = installed.manifest.permissions](const std::string& permission, bool allowed) {
        IntegrationSettings::grant(id, asked, permission, allowed);
    };
    info->onRestore = [safe = SafePointer<IntegrationsView>(this), id] {
        juce::MessageManager::callAsync([safe, id] { if (safe) safe->restore(id); });
    };
    auto window = std::make_unique<FreeWindow>(tr("integrations.info-window", "About {name}", {{"name", juce::String(installed.manifest.name)}}), info);
    window->onClose = info->onClose;
    clickableAboveAnyModal(*window);
    infos_[id] = std::move(window);
}

void IntegrationsView::showReadMe(const juce::String& name, const std::string& markdown) {
    if (markdown.empty()) return;
    readMe_ = std::make_unique<FreeWindow>(tr("integrations.read-me-window", "{name}: Read me", {{"name", name}}), new IntegrationReadMe(markdown));
    readMe_->onClose = [safe = SafePointer<IntegrationsView>(this)] {
        juce::MessageManager::callAsync([safe] { if (safe) safe->readMe_.reset(); });
    };
    clickableAboveAnyModal(*readMe_);
}

void IntegrationsView::restore(const std::string& id) {
    infos_.erase(id);
    std::string error;
    if (!IntegrationEdits::restore(id, error))
        say(tr("integrations.restore-failed", "Could not restore {name}: {reason}", {{"name", juce::String(id)}, {"reason", juce::String(error)}}));
    refresh();
}

IntegrationInfo* IntegrationsView::confirmationForTest() const {
    return confirmation_ == nullptr ? nullptr : dynamic_cast<IntegrationInfo*>(confirmation_->getContentComponent());
}

juce::Component* IntegrationsView::readMeForTest() const { return readMe_ == nullptr ? nullptr : readMe_->getContentComponent(); }

IntegrationInfo* IntegrationsView::infoForTest(const std::string& id) const {
    const auto it = infos_.find(id);
    return it == infos_.end() ? nullptr : dynamic_cast<IntegrationInfo*>(it->second->getContentComponent());
}

void IntegrationsView::say(const juce::String& text) { status_.setText(text, juce::dontSendNotification); }

void IntegrationsView::paint(juce::Graphics& g) { g.fillAll(Palette::background); }

void IntegrationsView::lookAndFeelChanged() {
    sheet::recolour(*this);
    repaint();
}

void IntegrationsView::resized() {
    auto r = sheet::placePageHead(getLocalBounds(), title_, intro_).withTrimmedBottom(kBottom);
    auto footer = r.removeFromBottom(kFooterH).withTrimmedTop(8);
    installBtn_.setBounds(footer.removeFromRight(kInstallW));
    footer.removeFromRight(8);
    offersBtn_.setBounds(footer.removeFromRight(kOffersW));
    footer.removeFromRight(8);
    folderBtn_.setBounds(footer.removeFromRight(kFolderW));
    status_.setBounds(footer);
    answers_.setBounds(r.removeFromBottom(answers_.preferredHeight()));
    viewport_.setBounds(r);
    const int width = r.getWidth() - viewport_.getScrollBarThickness();
    int y = 0;
    for (auto& row : rows_) {
        const int height = row->heightFor(width);
        row->setBounds(0, y, width, height);
        y += height;
    }
    list_.setSize(width, y);
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/plugins/OrganismManagerView.h"

#include <algorithm>
#include <cstddef>
#include <utility>

#include <juce_cryptography/juce_cryptography.h>

#include "core/packs/PackLoader.h"
#include "core/packs/PackRegistry.h"
#include "gui/app/Telemetry.h"
#include "gui/app/TelemetryEvents.h"
#include "gui/common/Languages.h"
#include "gui/common/Localisation.h"
#include "gui/sheet/CardFlow.h"
#include "gui/sheet/SheetCard.h"
#include "gui/style/LookAndFeel.h"
#include "hum/PackEntry.h"

namespace hum {

namespace {

constexpr int kBottom = 8;
constexpr int kFooterH = 38;
constexpr int kInstallW = 126;
constexpr int kCheckW = 140;
constexpr int kIconW = 26;
constexpr int kDefaultW = 600;
constexpr int kDefaultH = 460;
constexpr float kSmallFont = 11.5f;
constexpr const char* kPackManifestUrl = "https://humus.art/downloads/packs/versions.json";

juce::String fetch(const juce::String& url) {
    auto stream = juce::URL(url).createInputStream(
        juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs(8000));
    return stream ? stream->readEntireStreamAsString() : juce::String();
}

}

class OrganismManagerView::PackCard : public ListCard {
public:
    PackCard(const PackRegistry::Pack& pack, const PackUpdate* update)
        : ListCard(pack.manifest.id), id(pack.manifest.id),
          remove(IconGlyph::Trash, tr("organism-manager.uninstall", "Uninstall")),
          updateBtn(update == nullptr ? juce::String()
                                      : tr("organism-manager.update-to-version", "Update to v{version}", {{"version", juce::String(update->version)}})) {
        int classes = 0;
        for (const auto& c : pack.organisms) classes += (int) c.classes.size();
        const auto count = trn("organism-manager.organism-count", "{n} organism", "{n} organisms", classes);
        setHeading(juce::String(pack.manifest.name), tr("organism-manager.version", "v{version}", {{"version", juce::String(pack.manifest.version)}}));
        setState(pack.builtin ? tr("organism-manager.count-built-in", "{count}, built in", {{"count", count}})
                              : tr("organism-manager.count-installed", "{count}, installed", {{"count", count}}),
                 Tone::None);
        setAbout(update != nullptr && !update->notes.empty() ? juce::String(update->notes) : juce::String(pack.manifest.description));
        power().setTooltip(tr("organism-manager.switch-tip", "Switch the pack on or off: off takes its organisms out of the menus"));
        power().setToggleState(pack.enabled, juce::dontSendNotification);
        addChildComponent(remove);
        remove.setVisible(!pack.builtin);
        addChildComponent(updateBtn);
        updateBtn.setVisible(update != nullptr);
        addAction(remove, kIconW);
        addAction(updateBtn, updateBtn.bestWidth());
    }

    std::string id;
    IconButton remove;
    SheetButton updateBtn;
};

OrganismManagerView::OrganismManagerView() {
    title_.setText(tr("settings-category.packs", "Packs"), juce::dontSendNotification);
    addAndMakeVisible(title_);
    intro_.setText(tr("organism-manager.intro", "Each pack brings a family of organisms. Switch one off to take its organisms out of the menus."),
                   juce::dontSendNotification);
    sheet::stylePageHead(title_, intro_);
    addAndMakeVisible(intro_);
    viewport_.setViewedComponent(&list_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);
    installBtn_.setButtonText(tr("organism-manager.install-pack", "Install pack..."));
    installBtn_.onClick = [this] { chooseAndInstall(); };
    addAndMakeVisible(installBtn_);
    checkBtn_.setButtonText(tr("organism-manager.check-for-updates", "Check for updates"));
    checkBtn_.onClick = [this] { checkForUpdates(); };
    addAndMakeVisible(checkBtn_);
    status_.setColour(juce::Label::textColourId, Palette::textDim);
    status_.setFont(juce::FontOptions(kSmallFont));
    status_.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(status_);
    setSize(kDefaultW, kDefaultH);
    rebuildRows();
}

OrganismManagerView::~OrganismManagerView() = default;

const ListCard* OrganismManagerView::cardForTest(int i) const { return cards_.at((std::size_t) i).get(); }

bool OrganismManagerView::uninstallShownForTest(int i) const { return cards_.at((std::size_t) i)->remove.isVisible(); }

void OrganismManagerView::switchForTest(int i, bool on) { cards_.at((std::size_t) i)->power().setToggleState(on, juce::sendNotificationSync); }

void OrganismManagerView::rebuildRows() {
    cards_.clear();
    for (const auto& pack : PackRegistry::instance().packs()) {
        const auto found = std::find_if(updates_.begin(), updates_.end(), [&](const PackUpdate& u) { return u.id == pack.manifest.id; });
        auto card = std::make_unique<PackCard>(pack, found == updates_.end() ? nullptr : &*found);
        card->power().onClick = [this, c = card.get()] {
            const bool on = c->power().getToggleState();
            PackRegistry::instance().setPackEnabled(c->id, on);
            telemetryCount(telemetry::packToggle(c->id, on));
            changed();
        };
        card->remove.onClick = [this, id = card->id] { uninstall(id); };
        if (found != updates_.end()) card->updateBtn.onClick = [this, u = *found] { applyUpdate(u); };
        list_.addAndMakeVisible(*card);
        cards_.push_back(std::move(card));
    }
    resized();
    repaint();
}

void OrganismManagerView::paint(juce::Graphics& g) { g.fillAll(Palette::background); }

void OrganismManagerView::lookAndFeelChanged() {
    sheet::recolour(*this);
    repaint();
}

void OrganismManagerView::resized() {
    auto r = sheet::placePageHead(getLocalBounds(), title_, intro_).withTrimmedBottom(kBottom);
    auto footer = r.removeFromBottom(kFooterH).withTrimmedTop(8);
    installBtn_.setBounds(footer.removeFromRight(kInstallW));
    footer.removeFromRight(8);
    checkBtn_.setBounds(footer.removeFromRight(kCheckW));
    status_.setBounds(footer);
    viewport_.setBounds(r);
    const int width = r.getWidth() - viewport_.getScrollBarThickness();
    int y = 0;
    for (auto& card : cards_) {
        const int height = card->heightFor(width);
        card->setBounds(0, y, width, height);
        y += height;
    }
    list_.setSize(width, y);
}

void OrganismManagerView::changed() {
    i18n::refresh();
    if (onPacksChanged) onPacksChanged();
}

void OrganismManagerView::chooseAndInstall() {
    chooser_ = std::make_unique<juce::FileChooser>(tr("organism-manager.install-organism-pack", "Install organism pack"), juce::File(), "*.humpack");
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
        auto f = fc.getResult();
        if (f == juce::File{}) return;
        std::string err;
        if (PackLoader::instance().installHumpack(f, err)) {
            say(tr("organism-manager.installed", "Installed {pack}", {{"pack", f.getFileNameWithoutExtension()}}));
            rebuildRows();
            changed();
        } else {
            say(tr("organism-manager.install-failed", "Install failed: {reason}", {{"reason", juce::String(err)}}));
        }
    });
}

void OrganismManagerView::checkForUpdates() {
    checkBtn_.setEnabled(false);
    say(tr("organism-manager.checking-for-updates", "Checking for updates..."));
    std::vector<InstalledPack> installed;
    for (const auto& p : PackRegistry::instance().packs()) installed.push_back({p.manifest.id, p.manifest.version});
    const auto tag = PackLoader::platformTag();
    juce::Component::SafePointer<OrganismManagerView> safe(this);
    juce::Thread::launch([safe, installed, tag] {
        const auto json = fetch(kPackManifestUrl);
        auto ups = availableUpdates(json.toStdString(), installed, HUM_PACK_ABI, tag);
        const bool reached = json.isNotEmpty();
        juce::MessageManager::callAsync([safe, ups, reached] {
            if (auto* self = safe.getComponent()) self->onUpdatesFetched(ups, reached);
        });
    });
}

void OrganismManagerView::onUpdatesFetched(std::vector<PackUpdate> ups, bool reached) {
    checkBtn_.setEnabled(true);
    updates_ = std::move(ups);
    if (!reached)
        say(tr("organism-manager.could-not-reach", "Could not reach {host}", {{"host", juce::URL(kPackManifestUrl).getDomain()}}));
    else if (updates_.empty())
        say(tr("organism-manager.everything-is-up-to-date", "Everything is up to date"));
    else
        say(trn("organism-manager.updates-available", "{n} update available", "{n} updates available", (int) updates_.size()));
    rebuildRows();
}

void OrganismManagerView::applyUpdate(PackUpdate u) {
    if (!juce::String(u.url).startsWithIgnoreCase("https://")) {
        say(tr("organism-manager.refused-plain-url", "Refused: the update for {pack} is not offered over https", {{"pack", juce::String(u.id)}}));
        return;
    }
    if (u.sha256.size() != 64) {
        say(tr("organism-manager.refused-no-checksum", "Refused: the update for {pack} carries no checksum", {{"pack", juce::String(u.id)}}));
        return;
    }
    say(tr("organism-manager.downloading", "Downloading {pack} v{version}...", {{"pack", juce::String(u.id)}, {"version", juce::String(u.version)}}));
    juce::Component::SafePointer<OrganismManagerView> safe(this);
    juce::Thread::launch([safe, u] {
        auto tmp = juce::File::createTempFile(".humpack");
        bool ok = false;
        if (auto in = juce::URL(juce::String(u.url))
                          .createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs(15000))) {
            juce::FileOutputStream out(tmp);
            ok = out.openedOk() && out.writeFromInputStream(*in, -1) > 0;
        }
        juce::MessageManager::callAsync([safe, u, tmp, ok] {
            auto* self = safe.getComponent();
            if (self == nullptr) {
                tmp.deleteFile();
                return;
            }
            self->finishUpdate(u, tmp, ok);
        });
    });
}

void OrganismManagerView::finishUpdate(const PackUpdate& u, juce::File tmp, bool downloaded) {
    if (!downloaded) {
        say(tr("organism-manager.download-failed-for", "Download failed for {pack}", {{"pack", juce::String(u.id)}}));
        tmp.deleteFile();
        return;
    }
    std::string err;
    bool ok = false;
    {
        juce::FileInputStream in(tmp);
        const auto have = in.openedOk() ? juce::SHA256(in).toHexString().toLowerCase() : juce::String();
        if (have != juce::String(u.sha256))
            err = tr("organism-manager.checksum-mismatch", "the download's checksum does not match the manifest").toStdString();
        else
            ok = PackLoader::instance().installHumpack(tmp, err);
    }
    tmp.deleteFile();
    if (!ok) {
        say(tr("organism-manager.update-failed", "Update failed: {reason}", {{"reason", juce::String(err)}}));
        return;
    }
    say(tr("organism-manager.updated", "Updated {pack} to v{version}", {{"pack", juce::String(u.id)}, {"version", juce::String(u.version)}}));
    updates_.erase(std::remove_if(updates_.begin(), updates_.end(), [&](const PackUpdate& x) { return x.id == u.id; }), updates_.end());
    rebuildRows();
    changed();
}

void OrganismManagerView::uninstall(const std::string& id) {
    std::string err;
    if (PackLoader::instance().uninstallPack(id, err)) {
        say(tr("organism-manager.uninstalled", "Uninstalled {pack}", {{"pack", juce::String(id)}}));
        rebuildRows();
        changed();
    } else {
        say(tr("organism-manager.uninstall-failed", "Uninstall failed: {reason}", {{"reason", juce::String(err)}}));
    }
}

}

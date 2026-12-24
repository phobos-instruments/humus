// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/MainComponent.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "core/app/AppPaths.h"
#include "core/project/ProjectFolder.h"
#include "core/project/ShareRules.h"
#include "gui/app/FilePickWindow.h"
#include "gui/common/Dialogs.h"
#include "gui/common/Localisation.h"
#include "gui/host/ProjectArchive.h"
#include "gui/patcher/PatcherCanvas.h"
#include "gui/properties/PropertiesPane.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

juce::String folderOf(const std::string& path) {
    const auto dir = fileAt(path).getParentDirectory();
    const auto home = juce::File::getSpecialLocation(juce::File::userHomeDirectory);
    if (dir.isAChildOf(home)) return "~/" + dir.getRelativePathFrom(home);
    return dir.getFullPathName();
}

PickRow carriedRow(const share::Carried& f, const juce::String& where) {
    return {f.source, fileAt(f.source).getFileName(), where, f.bytes, {}, true};
}

void addUncarried(std::vector<PickRow>& rows, const share::CarryPlan& plan) {
    for (const auto& m : plan.missing)
        rows.push_back({m, juce::File::createFileWithoutCheckingPath(juce::String(m)).getFileName(), folderOf(m), 0,
                        tr("pick.missing", "missing"), false});
    for (const auto& l : plan.leftOut)
        rows.push_back({l, fileAt(l).getFileName(), folderOf(l), 0, tr("pick.not-media", "no box loads it"), false});
}

juce::String projectNameOf(const juce::String& patch) {
    return juce::File(juce::String(project::rootOf(patch.toStdString()))).getFileName();
}

juce::String zipNameOf(const share::ArchivePlan& plan) {
    return juce::String(plan.folder) + "." + project::share::kExtension;
}

}

void MainComponent::openPickWindow(PickOffer offer, const juce::String& title,
                                   std::function<void(std::vector<std::string>, std::vector<std::string>)> picked) {
    closePickWindow();
    auto content = std::make_unique<FilePickWindow>(std::move(offer));
    juce::Component::SafePointer<MainComponent> safe(this);
    content->onCancel = [safe] {
        juce::MessageManager::callAsync([safe] {
            if (safe != nullptr) safe->closePickWindow();
        });
    };
    content->onConfirm = [safe, picked](std::vector<std::string> ticked, std::vector<std::string> unticked) {
        juce::MessageManager::callAsync([safe, picked, ticked, unticked] {
            if (safe == nullptr) return;
            safe->closePickWindow();
            picked(ticked, unticked);
        });
    };
    pickWindow_ = std::move(content);
    juce::DialogWindow::LaunchOptions o;
    o.content.setNonOwned(pickWindow_.get());
    o.dialogTitle = title;
    o.dialogBackgroundColour = Palette::background;
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = false;
    dialogs::launch(o, this);
}

void MainComponent::closePickWindow() {
    if (pickWindow_ == nullptr) return;
    if (auto* dw = pickWindow_->findParentComponentOfClass<juce::DialogWindow>()) dw->exitModalState(0);
    pickWindow_.reset();
}

void MainComponent::collectFilesIntoProject() {
    if (project::rootOf(currentFile_.toStdString()).empty()) {
        dialogs::okCancel(juce::MessageBoxIconType::QuestionIcon, tr("collect.title", "Collect Files into Project"),
                          tr("collect.save-first",
                             "Collecting copies files into the patch's project folder, so save the patch as a project first."),
                          tr("collect.save-as", "Save As..."), tr("main-files.cancel", "Cancel"), this,
                          juce::ModalCallbackFunction::create([this](int yes) {
                              if (yes == 1) savePatchAs([this] { collectFilesIntoProject(); });
                          }));
        return;
    }
    share::CarryPlan plan;
    host_.collectPlan(plan);
    if (plan.files.empty()) {
        notify(tr("collect.nothing", "every file this patch uses is already in its project folder"));
        return;
    }
    PickOffer offer;
    offer.heading = tr("collect.heading",
                       "Copy the ticked files into {project} and point the boxes at the copies. "
                       "Untick a file to leave it where it is.",
                       {{"project", projectNameOf(currentFile_)}});
    offer.action = tr("collect.copy", "Collect");
    for (const auto& f : plan.files) offer.rows.push_back(carriedRow(f, folderOf(f.source)));
    addUncarried(offer.rows, plan);
    openPickWindow(std::move(offer), tr("collect.title", "Collect Files into Project"),
                   [this](std::vector<std::string> ticked, std::vector<std::string>) {
                       std::string err;
                       const int copied = host_.collectFiles(ticked, err);
                       if (copied < 0) {
                           notifyError(tr("collect.failed", "collecting failed: {reason}", {{"reason", juce::String(err)}}));
                           return;
                       }
                       propsPane_->syncFromModel();
                       refreshTimelinePanes();
                       canvas_->refresh();
                       savePatch([this, copied] {
                           notify(trn("collect.done", "copied {n} file into the project", "copied {n} files into the project",
                                      copied));
                       });
                   });
}

void MainComponent::sharePatch() {
    if (currentFile_.isEmpty() || host_.isDirty()) {
        dialogs::okCancel(juce::MessageBoxIconType::QuestionIcon, tr("share.title", "Share Patch"),
                          currentFile_.isEmpty()
                              ? tr("share.save-new", "Save the patch first, so the zip has its name.")
                              : tr("share.save-changes", "Save your changes first, so the zip holds them."),
                          tr("main-files.save", "Save"), tr("main-files.cancel", "Cancel"), this,
                          juce::ModalCallbackFunction::create([this](int yes) {
                              if (yes == 1) savePatch([this] { sharePatch(); });
                          }));
        return;
    }
    share::ArchivePlan plan;
    std::string err;
    if (!host_.sharePlan(plan, {}, err)) {
        notifyError(tr("share.failed", "sharing failed: {reason}", {{"reason", juce::String(err)}}));
        return;
    }
    const auto root = project::rootOf(currentFile_.toStdString());
    PickOffer offer;
    offer.heading = tr("share.heading",
                       "{name} will hold the patch and the ticked files, ready to send. "
                       "Your project stays as it is.",
                       {{"name", zipNameOf(plan)}});
    offer.action = tr("share.save-zip", "Save Zip...");
    offer.goesWithNone = true;
    for (const auto& f : plan.carried.files)
        offer.rows.push_back(carriedRow(f, !root.empty() && project::isInside(f.source, root)
                                               ? tr("pick.in-project", "in the project")
                                               : folderOf(f.source)));
    addUncarried(offer.rows, plan.carried);
    openPickWindow(std::move(offer), tr("share.title", "Share Patch"),
                   [this](std::vector<std::string>, std::vector<std::string> unticked) {
                       auto chosen = std::make_shared<share::ArchivePlan>();
                       std::string why;
                       if (!host_.sharePlan(*chosen, unticked, why)) {
                           notifyError(tr("share.failed", "sharing failed: {reason}", {{"reason", juce::String(why)}}));
                           return;
                       }
                       chooseWhereToShare(chosen);
                   });
}

void MainComponent::chooseWhereToShare(std::shared_ptr<share::ArchivePlan> plan) {
    const auto start = juce::File::getSpecialLocation(juce::File::userDesktopDirectory).getChildFile(zipNameOf(*plan));
    chooser_ = std::make_unique<juce::FileChooser>(tr("share.save-where", "Save the shared patch"), start,
                                                   juce::String("*.") + project::share::kExtension);
    chooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this, plan](const juce::FileChooser& fc) {
                              auto f = fc.getResult();
                              if (f == juce::File()) return;
                              if (!f.hasFileExtension(project::share::kExtension))
                                  f = f.withFileExtension(project::share::kExtension);
                              writeShare(plan, f);
                          });
}

void MainComponent::writeShare(std::shared_ptr<share::ArchivePlan> plan, const juce::File& target) {
    notify(tr("share.packing", "packing {name}...", {{"name", target.getFileName()}}));
    juce::Component::SafePointer<MainComponent> safe(this);
    juce::Thread::launch([plan, target, safe] {
        std::string err;
        const bool ok = share::writeArchive(*plan, pathOf(target), err);
        juce::MessageManager::callAsync([safe, ok, err, target] {
            if (safe == nullptr) return;
            if (!ok) {
                safe->notifyError(tr("share.failed", "sharing failed: {reason}", {{"reason", juce::String(err)}}));
                return;
            }
            safe->notify(tr("share.done", "shared as {name}", {{"name", target.getFileName()}}));
            target.revealToUser();
        });
    });
}

}

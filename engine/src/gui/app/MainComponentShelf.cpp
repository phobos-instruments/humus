// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/MainComponent.h"

#include <string>
#include <utility>

#include "core/app/AppPaths.h"
#include "core/browser/BrowserIndex.h"
#include "gui/browser/FileBrowserView.h"
#include "gui/common/Dialogs.h"
#include "gui/common/Localisation.h"

namespace hum {

namespace {

constexpr int kLongestReason = 200;
constexpr int kAllow = 1, kChoose = 2;

juce::String reasonText(const std::string& why) {
    auto text = juce::String::fromUTF8(why.c_str()).removeCharacters("\r\n\t").trim();
    if (text.length() > kLongestReason) text = text.substring(0, kLongestReason) + "...";
    return text;
}

}

void MainComponent::readIndex(const std::function<void(const browser::FileIndex&)>& read) {
    auto& index = browserIndex();
    index.startScanning();
    index.read([&read](const browser::FileIndex& i) { read(i); });
}

bool MainComponent::indexing() { return browserIndex().anyPlacePending(); }

void MainComponent::shareFolder(const juce::File& dir, const std::function<void(FolderAnswer)>& done) {
    askingForFolder_ = false;
    if (!dir.isDirectory()) { done({{}, true}); return; }
    const auto path = pathOf(dir);
    auto& index = browserIndex();
    index.edit([&path](browser::FileIndex& i) { i.watch(path); });
    index.startScanning();
    index.rescan();
    if (libraryView_ != nullptr) libraryView_->refreshNow();
    done({path, false});
}

void MainComponent::askForFolder(const std::string& path, const std::string& why, std::function<void(FolderAnswer)> done) {
    if (askingForFolder_) { done({{}, false, true}); return; }
    askingForFolder_ = true;
    const auto asked = path.empty() ? juce::File() : fileAt(path);
    const bool named = asked.isDirectory();
    const auto reason = reasonText(why);
    auto choose = [this, done, asked] {
        folderChooser_ = std::make_unique<juce::FileChooser>(
            tr("folder-request.choose", "Choose a folder of sounds to share with the AI client"),
            asked.isDirectory() ? asked : juce::File::getSpecialLocation(juce::File::userHomeDirectory));
        folderChooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                    [this, done](const juce::FileChooser& fc) { shareFolder(fc.getResult(), done); });
    };
    auto answered = [this, done, asked, choose](int result) {
        if (result == kAllow) shareFolder(asked, done);
        else if (result == kChoose) choose();
        else { askingForFolder_ = false; done({{}, true}); }
    };
    const auto title = tr("folder-request.title", "Share a folder with an AI client?");
    const auto said = reason.isEmpty() ? juce::String()
                                       : "\n\n" + tr("folder-request.reason", "It says: \"{reason}\"", {{"reason", reason}});
    const auto after = "\n\n" + tr("folder-request.after", "The folder joins your Library's watched folders, where you can remove it again.");
    if (named) {
        const auto text = tr("folder-request.named", "An AI client wants to search {folder} for sounds.",
                             {{"folder", asked.getFullPathName()}}) + said + after;
        dialogs::yesNoCancel(juce::MessageBoxIconType::QuestionIcon, title, text, tr("folder-request.allow", "Allow"),
                             tr("folder-request.choose-button", "Choose Folder..."), tr("folder-request.dont", "Don't"), this,
                             juce::ModalCallbackFunction::create([answered](int r) { answered(r == 1 ? kAllow : r == 2 ? kChoose : 0); }));
        return;
    }
    const auto text = tr("folder-request.unnamed", "An AI client wants to search a folder of yours for sounds. Which one should it be?") + said + after;
    dialogs::okCancel(juce::MessageBoxIconType::QuestionIcon, title, text, tr("folder-request.choose-button", "Choose Folder..."),
                      tr("folder-request.dont", "Don't"), this,
                      juce::ModalCallbackFunction::create([answered](int r) { answered(r == 1 ? kChoose : 0); }));
}

}

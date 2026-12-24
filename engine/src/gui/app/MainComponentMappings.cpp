// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/MainComponent.h"

#include <string>
#include <utility>

#include "gui/common/Dialogs.h"
#include "gui/common/Localisation.h"
#include "gui/host/MappingTransfer.h"
#include "io/MappingFile.h"

namespace hum {

namespace {

constexpr const char* kMappingExtension = "hummap";
constexpr const char* kMappingFilter = "*.hummap";

juce::String joined(const std::vector<std::string>& names) {
    juce::StringArray out;
    for (const auto& n : names) out.add(juce::String(n));
    return out.joinIntoString(", ");
}

}

void MainComponent::exportMappingsFile() {
    const auto set = patchMappings(host_);
    if (set.mappingCount() == 0) {
        dialogs::message(juce::MessageBoxIconType::InfoIcon, tr("mappings.export-title", "Export Mappings"),
                         tr("mappings.nothing-to-export", "This patch has no MIDI or OSC mappings to export."), this);
        return;
    }
    const auto stem = currentFile_.isEmpty() ? tr("mappings.default-name", "Mappings")
                                             : juce::File(currentFile_).getFileNameWithoutExtension();
    const auto start = lastDir(true).getChildFile(stem).withFileExtension(kMappingExtension);
    chooser_ = std::make_unique<juce::FileChooser>(tr("mappings.export-to", "Export mappings to"), start,
                                                   kMappingFilter);
    chooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this, text = writeMappingFile(set)](const juce::FileChooser& fc) {
        auto f = fc.getResult();
        if (f == juce::File()) return;
        if (!f.hasFileExtension(kMappingExtension)) f = f.withFileExtension(kMappingExtension);
        rememberDir(f, true);
        if (!f.replaceWithText(juce::String(text)))
            notifyError(tr("mappings.export-failed", "Could not write {name}", {{"name", f.getFileName()}}));
    });
}

void MainComponent::importMappingsFile() {
    chooser_ = std::make_unique<juce::FileChooser>(tr("mappings.import-from", "Import mappings from"),
                                                   lastDir(false), kMappingFilter);
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this](const juce::FileChooser& fc) {
        const auto f = fc.getResult();
        if (f == juce::File()) return;
        rememberDir(f, false);
        MappingSet set;
        std::string error;
        if (!readMappingFile(f.loadFileAsString().toStdString(), set, error) || set.mappingCount() == 0) {
            dialogs::message(juce::MessageBoxIconType::WarningIcon, tr("mappings.import-title", "Import Mappings"),
                             tr("mappings.not-a-mapping-file", "{name} holds no Humus mappings.",
                                {{"name", f.getFileName()}}), this);
            return;
        }
        placeImportedMappings(std::move(set));
    });
}

void MainComponent::placeImportedMappings(MappingSet set) {
    const auto plan = placeMappings(set, host_.model());
    auto finish = [this, set, plan](bool replace) {
        hum::importMappings(host_, set, plan, replace);
        if (plan.unplaced.empty()) return;
        dialogs::message(juce::MessageBoxIconType::InfoIcon, tr("mappings.import-title", "Import Mappings"),
                         tr("mappings.left-out",
                            "These boxes are not in this patch, so their mappings were left out: {names}. "
                            "A mapping goes to the box with the same name and kind, or else to a box of the same kind.",
                            {{"names", joined(plan.unplaced)}}), this);
    };
    const auto conflicts = mappingConflicts(host_, set, plan);
    if (conflicts == 0) { finish(false); return; }
    dialogs::okCancel(juce::MessageBoxIconType::QuestionIcon, tr("mappings.import-title", "Import Mappings"),
                      trn("mappings.conflicts",
                          "{n} imported mapping uses a control this patch already maps. Replace this patch's, or keep it?",
                          "{n} imported mappings use controls this patch already maps. Replace this patch's, or keep them?",
                          (int) conflicts),
                      tr("mappings.replace", "Replace"), tr("mappings.keep", "Keep"), this,
                      juce::ModalCallbackFunction::create([finish](int replace) { finish(replace == 1); }));
}

}

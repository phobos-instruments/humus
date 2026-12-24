// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/EngineHost.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "core/app/AppPaths.h"
#include "core/project/ProjectFolder.h"
#include "core/project/ShareRules.h"
#include "gui/host/MediaFate.h"
#include "gui/host/ProjectArchive.h"
#include "io/MediaRefs.h"
#include "io/PatchFormat.h"
#include "io/PatchWriter.h"

namespace hum {

namespace {

constexpr const char* kShareScratch = "hum-share";

std::string relativeTo(const std::string& file, const std::string& root) {
    return fileAt(file).getRelativePathFrom(fileAt(root)).replaceCharacter('\\', '/').toStdString();
}

bool listed(const std::vector<std::string>& list, const std::string& what) {
    return std::find(list.begin(), list.end(), what) != list.end();
}

void noteOnce(std::vector<std::string>& list, const std::string& what) {
    if (!listed(list, what)) list.push_back(what);
}

void noteUncarried(share::CarryPlan& plan, share::Fate fate, const media::Ref& ref) {
    if (fate == share::Fate::Missing) noteOnce(plan.missing, ref.text);
    else if (fate == share::Fate::LeftOut) noteOnce(plan.leftOut, pathOf(ref.resolved));
}

project::Shelves collectShelves(const std::string& root) {
    project::Shelves shelves;
    shelves.root = root;
    shelves.sharedRecordings = pathOf(userRecordingsDir());
    return shelves;
}

bool holdsAFileSlot(const PatchDocumentModel& model, const media::Ref& ref) {
    if (ref.isClip()) return true;
    const auto* cm = model.byName(ref.organism);
    if (cm == nullptr) return false;
    return std::any_of(cm->properties.begin(), cm->properties.end(),
                       [&ref](const Parameter& p) { return p.name == ref.param && p.type == "soundfile"; });
}

std::string shareName(const std::string& docPath) {
    const auto stem = docPath.empty() ? juce::String() : fileAt(docPath).getFileNameWithoutExtension();
    return (stem.isEmpty() ? juce::String("Untitled") : stem).toStdString();
}

}

void EngineHost::collectPlan(share::CarryPlan& out) const {
    out = {};
    const auto root = project::rootOf(docPath_);
    const auto shelves = collectShelves(root);
    for (const auto& ref : media::refsOf(model_, documentDir())) {
        const auto fate = share::fateOf(ref);
        if (fate != share::Fate::Carry) {
            noteUncarried(out, fate, ref);
            continue;
        }
        const auto source = pathOf(ref.resolved);
        if (root.empty() || project::isInside(source, root)) continue;
        if (std::any_of(out.files.begin(), out.files.end(), [&](const auto& f) { return f.source == source; })) continue;
        out.files.push_back({source, relativeTo(project::exportTarget(source, shelves), root),
                             (std::uint64_t) ref.resolved.getSize()});
    }
}

int EngineHost::collectFiles(const std::vector<std::string>& chosen, std::string& error) {
    const auto root = project::rootOf(docPath_);
    if (root.empty()) {
        error = "the patch is not saved as a project yet";
        return -1;
    }
    const auto shelves = collectShelves(root);
    std::map<std::string, std::string> copied;
    std::vector<std::pair<media::Ref, std::string>> moves;
    for (const auto& ref : media::refsOf(model_, documentDir())) {
        if (share::fateOf(ref) != share::Fate::Carry) continue;
        const auto source = pathOf(ref.resolved);
        if (project::isInside(source, root) || !listed(chosen, source)) continue;
        auto& text = copied[source];
        if (text.empty()) text = project::gatheredCopy(source, project::exportTarget(source, shelves));
        if (text.empty()) {
            error = "could not copy " + source;
            return -1;
        }
        moves.emplace_back(ref, text);
    }
    if (moves.empty()) return 0;
    pushUndo();
    for (const auto& [ref, text] : moves) {
        if (!ref.isClip()) {
            setParamText(ref.organism, ref.param, text);
            continue;
        }
        share::pointAt(model_, ref, text);
        dirty_ = true;
        ++changeStamp_;
        syncPattern(ref.organism);
    }
    return (int) copied.size();
}

bool EngineHost::sharePlan(share::ArchivePlan& out, const std::vector<std::string>& leaveOut, std::string& error) {
    out = {};
    prepareSnapshot();
    auto copy = model_;
    const auto root = project::rootOf(docPath_);
    const auto name = shareName(docPath_);
    out.folder = name + project::kFolderSuffix;
    out.patchName = name + "." + kPatchExt;
    const auto scratch = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile(kShareScratch)
                             .getChildFile(juce::String(out.folder));
    const auto virtualRoot = pathOf(scratch);
    auto shelves = collectShelves(virtualRoot);
    shelves.formerRoot = root;
    std::vector<std::string> taken;
    std::map<std::string, std::string> storedFor;
    for (const auto& ref : media::refsOf(copy, documentDir())) {
        const auto fate = share::fateOf(ref);
        if (fate == share::Fate::Missing || fate == share::Fate::LeftOut) {
            noteUncarried(out.carried, fate, ref);
            if (holdsAFileSlot(copy, ref)) share::pointAt(copy, ref, ref.leaf().toStdString());
        }
        if (fate != share::Fate::Carry) continue;
        const auto source = pathOf(ref.resolved);
        if (listed(leaveOut, source)) {
            if (holdsAFileSlot(copy, ref)) share::pointAt(copy, ref, ref.leaf().toStdString());
            continue;
        }
        auto& stored = storedFor[source];
        if (stored.empty()) {
            const auto wanted = !root.empty() && project::isInside(source, root)
                                    ? relativeTo(source, root)
                                    : relativeTo(project::exportTarget(source, shelves), virtualRoot);
            stored = project::share::storedName(wanted, taken);
            out.carried.files.push_back({source, stored, (std::uint64_t) ref.resolved.getSize()});
        }
        share::pointAt(copy, ref, pathOf(scratch.getChildFile(juce::String(stored))));
    }
    out.patchText = writePatchTextBeside(copy, virtualRoot, original_.get());
    if (out.bytes() > project::share::kMostBytes) {
        error = "the patch and its files come to more than "
                + std::to_string(project::share::kMostBytes / 1000000) + " MB, the most one zip can hold";
        return false;
    }
    return true;
}

}

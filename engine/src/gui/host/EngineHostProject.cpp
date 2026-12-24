// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/EngineHost.h"

#include <string>
#include <utility>
#include <vector>

#include "core/app/AppPaths.h"
#include "core/project/ProjectFolder.h"
#include "gui/common/Localisation.h"
#include "gui/host/MediaFate.h"
#include "hum/caps/Files.h"
#include "io/MediaRefs.h"
#include "io/PatchWriter.h"

namespace hum {

namespace {

project::Shelves shelvesFor(const std::string& path, const std::string& former) {
    project::Shelves shelves;
    shelves.root = project::rootOf(path);
    shelves.formerRoot = project::rootOf(former);
    if (shelves.formerRoot == shelves.root) shelves.formerRoot.clear();
    shelves.sharedRecordings = pathOf(userRecordingsDir());
    return shelves;
}

juce::String couldNotCreate(const std::string& folder) {
    return tr("engine-host.could-not-create", "could not create {path}", {{"path", juce::String(folder)}});
}

}

Parameter& EngineHost::soundSlot(OrganismModel& cm, const std::string& param) {
    for (auto& p : cm.properties)
        if (p.name == param) return p;
    Parameter np;
    np.index = (int) cm.properties.size();
    np.name = param;
    np.type = "soundfile";
    cm.properties.push_back(np);
    return cm.properties.back();
}

void EngineHost::keepSessionAudioIn(const std::string& folder) {
    const auto dir = fileAt(folder);
    for (auto& cm : model_.organisms) {
        auto* sa = dynamic_cast<SessionAudioKeep*>(liveOrganism(cm.name));
        if (sa == nullptr) continue;
        const auto prefix = dir.getChildFile(juce::File::createLegalFileName(juce::String(cm.name)));
        std::vector<std::pair<std::string, std::string>> vals;
        if (!sa->keepSessionAudio(pathOf(prefix), vals)) continue;
        for (const auto& [param, text] : vals) adoptSessionText(cm, param, text);
    }
}

void EngineHost::adoptSessionText(OrganismModel& cm, const std::string& param, const std::string& text) {
    auto& slot = soundSlot(cm, param);
    slot.text = text;
    slot.userEdited = true;
    const auto forDsp = textForDsp(cm.name, text);
    {
        const AudioLock::Scope sl(lock_);
        if (auto* o = graph_ ? graph_->find(cm.name) : nullptr) {
            if (auto* pp = o->params.byName(param)) pp->text = forDsp;
            else {
                Parameter np;
                np.index = (int) o->params.all().size();
                np.name = param;
                np.text = forDsp;
                o->params.add(np);
            }
        }
    }
    if (auto* o = graph_ ? graph_->find(cm.name) : nullptr) o->onTextChanged(param, forDsp);
}

int EngineHost::rebaseMissingMedia(const std::string& from, const std::string& to) {
    int done = 0;
    for (bool again = true; again;) {
        again = false;
        for (const auto& ref : missingMedia()) {
            const auto moved = project::rebased(pathOf(ref.resolved), from, to);
            if (moved.empty() || !fileAt(moved).existsAsFile()) continue;
            if (const int n = relocateMedia(ref, fileAt(moved)); n > 0) {
                done += n;
                again = true;
                break;
            }
        }
    }
    if (done > 0)
        for (const auto& cm : model_.organisms)
            if (auto* sa = dynamic_cast<SessionAudio*>(liveOrganism(cm.name))) sa->loadSessionAudio();
    return done;
}

bool EngineHost::saveIntoProject(const std::string& chosen, std::string& landed,
                                 std::string& error) {
    const auto target = project::landingFor(chosen);
    const auto folder = pathOf(fileAt(target).getParentDirectory());
    if (!fileAt(chosen).existsAsFile() && !project::mark(folder)) {
        error = couldNotCreate(folder).toStdString();
        return false;
    }
    if (!saveFile(target, error)) return false;
    landed = target;
    return true;
}

void EngineHost::gatherRecordingsFor(const std::string& path) {
    const auto shelves = shelvesFor(path, docPath_);
    if (shelves.root.empty()) return;
    for (const auto& ref : media::refsOf(model_, documentDir())) {
        if (!ref.exists || !ref.resolved.existsAsFile()) continue;
        const auto source = pathOf(ref.resolved);
        const auto wanted = project::gatherTarget(source, shelves);
        if (wanted.empty()) continue;
        if (const auto text = project::gatheredCopy(source, wanted); !text.empty()) share::pointAt(model_, ref, text);
    }
    project::pruneEmptyFolders(shelves.sharedRecordings);
}

void EngineHost::exportSessionAudioInto(PatchDocumentModel& copy, const std::string& path) {
    const auto dir = fileAt(project::loopsDirFor(path));
    for (auto& cm : copy.organisms) {
        auto* sa = dynamic_cast<SessionAudioExport*>(liveOrganism(cm.name));
        if (sa == nullptr) continue;
        const auto prefix = dir.getChildFile(juce::File::createLegalFileName(juce::String(cm.name)));
        std::vector<std::pair<std::string, std::string>> vals;
        if (!sa->exportSessionAudio(pathOf(prefix), vals)) continue;
        for (const auto& [param, text] : vals) {
            auto& slot = soundSlot(cm, param);
            slot.text = text;
            slot.userEdited = true;
        }
    }
}

bool EngineHost::exportProject(const std::string& chosen, std::string& landed, std::string& error) {
    const auto target = project::projectLandingFor(chosen);
    const auto folder = target.empty() ? std::string() : pathOf(fileAt(target).getParentDirectory());
    if (target.empty() || !project::mark(folder)) {
        error = couldNotCreate(folder.empty() ? chosen : folder).toStdString();
        return false;
    }
    prepareSnapshot();
    auto copy = model_;
    exportSessionAudioInto(copy, target);
    const auto shelves = shelvesFor(target, docPath_);
    for (const auto& ref : media::refsOf(copy, documentDir())) {
        if (share::fateOf(ref) != share::Fate::Carry) continue;
        const auto source = pathOf(ref.resolved);
        const auto wanted = project::exportTarget(source, shelves);
        if (wanted.empty()) continue;
        const auto text = project::gatheredCopy(source, wanted);
        if (text.empty()) {
            error = tr("engine-host.could-not-copy", "could not copy {path}", {{"path", ref.resolved.getFullPathName()}})
                        .toStdString();
            return false;
        }
        share::pointAt(copy, ref, text);
    }
    if (!writePatchFile(target, copy, error, original_.get())) return false;
    landed = target;
    return true;
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "core/app/AppPaths.h"
#include "core/browser/FileKind.h"
#include "core/browser/SharedFiles.h"
#include "core/project/ProjectFolder.h"
#include "gui/api/ToolInput.h"
#include "gui/host/FileShelf.h"
#include "gui/host/PatchSaver.h"

namespace hum {

using namespace toolinput;

namespace {

constexpr int kFindDefault = 25;
constexpr int kFindMost = 200;

bool packReference(const std::string& text) {
    const auto colon = text.find(':');
    return colon != std::string::npos && colon > 0 && colon + 1 < text.size()
        && text[colon + 1] != '/' && text[colon + 1] != '\\';
}

bool climbsOut(const std::string& text) {
    return text.find("../") != std::string::npos || text.find("..\\") != std::string::npos;
}

std::optional<std::vector<browser::Kind>> kindsOf(const juce::var& asked, juce::String& error) {
    std::vector<browser::Kind> out;
    juce::StringArray words;
    if (const auto* list = asked.getArray()) for (const auto& w : *list) words.add(w.toString());
    else if (asked.toString().isNotEmpty()) words.add(asked.toString());
    for (const auto& w : words) {
        browser::Kind k;
        if (!browser::parseKindWord(w.trim().toLowerCase().toStdString(), k) || k == browser::Kind::Folder) {
            error = wrong("kind", "must be sample, midi, video, ir, bank, scale, shader, preset, patch, project or other");
            return std::nullopt;
        }
        out.push_back(k);
    }
    return out;
}

juce::var fileJson(const browser::Found& f) {
    const auto& e = *f.entry;
    auto* o = new juce::DynamicObject();
    o->setProperty("path", juce::String(e.path));
    o->setProperty("kind", juce::String(browser::kindWord(e.kind)));
    if (e.facts.seconds > 0.0) o->setProperty("seconds", rounded(e.facts.seconds));
    if (e.facts.bpm > 0.0) o->setProperty("bpm", rounded(e.facts.bpm));
    if (!e.facts.key.empty()) o->setProperty("key", juce::String(e.facts.key));
    if (e.rating > 0) o->setProperty("rating", e.rating);
    if (e.favourite) o->setProperty("favourite", true);
    if (!e.tags.empty()) {
        juce::Array<juce::var> tags;
        for (const auto& t : e.tags) tags.add(juce::String(t));
        o->setProperty("tags", tags);
    }
    if (f.offline) o->setProperty("offline", true);
    return juce::var(o);
}

juce::Array<juce::var> textList(const std::vector<std::string>& items) {
    juce::Array<juce::var> out;
    for (const auto& i : items) out.add(juce::String(i));
    return out;
}

}

browser::SharedPlaces ToolRunner::sharedPlaces() {
    browser::PatchPlaces patch;
    patch.library = {pathOf(userContentRoot()), pathOf(userPatchesDir()), pathOf(userRecordingsDir()), pathOf(userPresetsDir())};
    if (auto* saver = host_.patchSaver())
        if (const auto open = saver->openPatchFile(); !open.empty()) patch.projectFolder = project::rootOf(open);
    for (const auto& o : host_.model().organisms)
        for (const auto& p : o.properties)
            if (!p.text.empty() && !packReference(p.text) && juce::File::isAbsolutePath(juce::String(p.text)))
                patch.patchFiles.push_back(pathOf(juce::File(juce::String(p.text))));
    browser::SharedPlaces out;
    if (auto* shelf = host_.fileShelf())
        shelf->readIndex([&](const browser::FileIndex& index) { out = browser::sharedPlaces(index, patch); });
    else
        out = browser::sharedPlaces(browser::FileIndex{}, patch);
    return out;
}

std::optional<juce::String> ToolRunner::fileTextRefusal(const std::string& param, std::string& text) {
    if (text.empty() || packReference(text)) return std::nullopt;
    if (juce::File::isAbsolutePath(juce::String(text))) {
        juce::String error;
        const auto full = sharedFile(juce::String(text), "text", sharedPlaces(), "a file", error);
        if (!full) return error;
        text = *full;
        return std::nullopt;
    }
    if (climbsOut(text) || (param.rfind("File", 0) == 0 && text.find_first_of("/\\") != std::string::npos))
        return wrong("text", "must be the absolute path of a file, not a relative one");
    return std::nullopt;
}

juce::String ToolRunner::findFilesTool(const juce::var& in) {
    auto* shelf = host_.fileShelf();
    if (shelf == nullptr) return "error: this Humus has no Library to search (the plug-in shares none)";
    juce::String error;
    const auto kinds = kindsOf(in["kind"], error);
    if (!kinds) return error;
    browser::FindRequest request;
    request.words = text(in, "words");
    request.kinds = *kinds;
    request.collection = text(in, "collection");
    const auto limit = number(in, "limit").value_or((double) kFindDefault);
    request.limit = juce::jlimit(1, kFindMost, (int) limit);
    const auto shared = sharedPlaces();
    if (const auto folder = in["folder"].toString(); folder.isNotEmpty()) {
        if (!juce::File::isAbsolutePath(folder)) return wrong("folder", "must be an absolute path, not a relative one");
        request.folder = pathOf(juce::File(folder));
    }
    juce::var answer;
    shelf->readIndex([&](const browser::FileIndex& index) {
        const auto found = browser::findShared(index, shared, request);
        if (found.refused == "folder") { error = outsideShared("folder"); return; }
        if (found.refused == "collection") { error = wrong("collection", "names no collection; the person has: "
                                                                + juce::StringArray(textList(shared.collections)).joinIntoString(", ")); return; }
        juce::Array<juce::var> files;
        for (const auto& f : found.files) files.add(fileJson(f));
        answer = object({{"files", files}, {"more", found.more}, {"folders", textList(shared.folders)},
                         {"collections", textList(shared.collections)}});
    });
    if (error.isNotEmpty()) return error;
    if (shelf->indexing()) answer.getDynamicObject()->setProperty("indexing", true);
    return jsonText(answer);
}

void ToolRunner::requestFolderAsync(const ToolCall& c, Done done) {
    auto* shelf = host_.fileShelf();
    if (shelf == nullptr) { done("error: this Humus has no Library to add a folder to (the plug-in shares none)"); return; }
    if (auto kept = folderAsk_.takeKept()) { done(*kept); return; }
    if (folderAsk_.open()) { folderAsk_.wait(std::move(done), folderAnswerWithinMs_); return; }
    const auto asked = c.input["folder"].toString();
    std::string path;
    if (asked.isNotEmpty()) {
        if (!juce::File::isAbsolutePath(asked)) { done(wrong("folder", "must be an absolute path, not a relative one")); return; }
        path = pathOf(juce::File(asked));
        if (browser::shares(sharedPlaces(), path)) { done(jsonText(object({{"already", juce::String(path)}}))); return; }
    }
    folderAsk_.begin();
    folderAsk_.wait(std::move(done), folderAnswerWithinMs_);
    shelf->askForFolder(path, text(c.input, "why"), [this, alive = alive_](FileShelf::FolderAnswer a) {
        if (!*alive) return;
        if (a.busy) folderAsk_.settle("error: the person is already being asked for a folder; wait for that answer");
        else if (a.declined) folderAsk_.settle(jsonText(object({{"declined", true}})));
        else folderAsk_.settle(jsonText(object({{"added", juce::String(a.added)}, {"indexing", true}})));
    });
}

}

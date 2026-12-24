// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/browser/SharedFiles.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>

#include "core/browser/BrowserQuery.h"
#include "core/browser/FolderScan.h"
#include "hum/FileBytes.h"

namespace hum::browser {

namespace {

bool separator(char c) { return c == '/' || c == '\\'; }

void addFolder(std::vector<std::string>& to, const std::string& folder) {
    if (folder.empty()) return;
    const auto normal = normalPath(folder);
    if (std::find(to.begin(), to.end(), normal) == to.end()) to.push_back(normal);
}

bool inCollection(const FileIndex& index, const std::string& name, const std::string& path) {
    const auto* c = index.collection(name);
    if (c == nullptr) return false;
    for (const auto& p : c->paths)
        if (normalPath(p) == path) return true;
    return false;
}

bool ranksAbove(const Entry& a, const Entry& b) {
    if (a.favourite != b.favourite) return a.favourite;
    if (a.rating != b.rating) return a.rating > b.rating;
    if (a.lastUsed != b.lastUsed) return a.lastUsed > b.lastUsed;
    return a.path < b.path;
}

}

std::string normalPath(const std::string& path) {
    if (path.empty()) return {};
    auto normal = utf8Text(utf8Path(path).lexically_normal());
    while (normal.size() > 1 && separator(normal.back())) normal.pop_back();
    return normal;
}

bool insideFolder(const std::string& path, const std::string& folder) {
    const auto p = normalPath(path), f = normalPath(folder);
    if (f.empty() || p.size() < f.size() || p.compare(0, f.size(), f) != 0) return false;
    return p.size() == f.size() || separator(p[f.size()]) || separator(f.back());
}

SharedPlaces sharedPlaces(const FileIndex& index, const PatchPlaces& patch) {
    SharedPlaces out;
    for (const auto& place : patch.library) addFolder(out.folders, place);
    for (const auto& dir : index.watched()) addFolder(out.folders, dir);
    addFolder(out.folders, patch.projectFolder);
    for (const auto& c : index.collections()) {
        out.collections.push_back(c.name);
        for (const auto& p : c.paths) out.files.push_back(normalPath(p));
    }
    for (const auto& f : patch.patchFiles) out.files.push_back(normalPath(f));
    return out;
}

bool shares(const SharedPlaces& places, const std::string& path) {
    if (path.empty() || !utf8Path(path).is_absolute()) return false;
    const auto normal = normalPath(path);
    for (const auto& f : places.files)
        if (f == normal) return true;
    for (const auto& folder : places.folders)
        if (insideFolder(normal, folder)) return true;
    return false;
}

FindAnswer findShared(const FileIndex& index, const SharedPlaces& places, const FindRequest& request) {
    FindAnswer out;
    if (!request.folder.empty() && !shares(places, request.folder)) {
        out.refused = "folder";
        return out;
    }
    if (!request.collection.empty() && index.collection(request.collection) == nullptr) {
        out.refused = "collection";
        return out;
    }
    auto query = parseQuery(request.words);
    if (!request.kinds.empty()) query.lockKinds(request.kinds);
    std::vector<const Entry*> pool;
    for (const auto& [path, entry] : index.entries()) {
        if (entry.kind == Kind::Folder || !shares(places, path)) continue;
        if (!request.folder.empty() && !insideFolder(path, request.folder)) continue;
        if (!request.collection.empty() && !inCollection(index, request.collection, normalPath(path))) continue;
        pool.push_back(&entry);
    }
    auto matched = query.empty() ? pool : filter(pool, query);
    std::stable_sort(matched.begin(), matched.end(), [](const Entry* a, const Entry* b) { return ranksAbove(*a, *b); });
    const auto limit = (std::size_t) std::max(0, request.limit);
    for (std::size_t i = 0; i < matched.size() && i < limit; ++i)
        out.files.push_back({matched[i], onMissingDrive(matched[i]->path)});
    out.more = matched.size() > limit ? (int) (matched.size() - limit) : 0;
    return out;
}

}

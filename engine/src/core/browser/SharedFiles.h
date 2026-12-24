// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/browser/BrowserEntry.h"
#include "core/browser/FileIndex.h"

namespace hum::browser {

struct SharedPlaces {
    std::vector<std::string> folders;
    std::vector<std::string> files;
    std::vector<std::string> collections;
};

struct PatchPlaces {
    std::vector<std::string> library;
    std::string projectFolder;
    std::vector<std::string> patchFiles;
};

std::string normalPath(const std::string& path);
bool insideFolder(const std::string& path, const std::string& folder);
SharedPlaces sharedPlaces(const FileIndex& index, const PatchPlaces& patch);
bool shares(const SharedPlaces& places, const std::string& path);

struct FindRequest {
    std::string words;
    std::vector<Kind> kinds;
    std::string folder;
    std::string collection;
    int limit = 25;
};

struct Found {
    const Entry* entry = nullptr;
    bool offline = false;
};

struct FindAnswer {
    std::vector<Found> files;
    int more = 0;
    std::string refused;
};

FindAnswer findShared(const FileIndex& index, const SharedPlaces& places, const FindRequest& request);

}

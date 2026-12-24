// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/project/ShareRules.h"

#include <algorithm>
#include <array>
#include <cctype>

#include "core/browser/FileKind.h"
#include "core/project/ProjectFolder.h"
#include "hum/FileBytes.h"

namespace hum::project {

namespace {

constexpr std::array<const char*, 9> kLoadableExtras{
    {".png", ".jpg", ".jpeg", ".gif", ".cube", ".rx2", ".rex", ".syn", ".kbm"}};

constexpr std::array<browser::Kind, 8> kLoadableKinds{{
    browser::Kind::Sound, browser::Kind::Impulse, browser::Kind::Bank, browser::Kind::Midi,
    browser::Kind::Scale, browser::Kind::Shader, browser::Kind::Video, browser::Kind::Preset}};

}

bool travels(const std::string& path) {
    const auto kind = browser::kindOfFile(path);
    if (std::find(kLoadableKinds.begin(), kLoadableKinds.end(), kind) != kLoadableKinds.end()) return true;
    const auto ext = lowerExtension(path);
    return std::any_of(kLoadableExtras.begin(), kLoadableExtras.end(),
                       [&ext](const char* e) { return ext == e; });
}

}

namespace hum::project::share {

namespace {

std::string folded(std::string name) {
    for (auto& c : name) c = (char) std::tolower((unsigned char) c);
    return name;
}

bool takenAlready(const std::vector<std::string>& taken, const std::string& name) {
    const auto key = folded(name);
    return std::any_of(taken.begin(), taken.end(), [&key](const std::string& t) { return folded(t) == key; });
}

}

std::string storedName(const std::string& wanted, std::vector<std::string>& taken) {
    const auto dot = wanted.find_last_of('.');
    const auto slash = wanted.find_last_of('/');
    const bool hasExt = dot != std::string::npos && (slash == std::string::npos || dot > slash);
    const auto stem = hasExt ? wanted.substr(0, dot) : wanted;
    const auto ext = hasExt ? wanted.substr(dot) : std::string();
    auto name = wanted;
    for (int n = 2; takenAlready(taken, name); ++n)
        name = stem + " (" + std::to_string(n) + ")" + ext;
    taken.push_back(name);
    return name;
}

}

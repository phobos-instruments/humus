// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/annotations/Annotations.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <set>

namespace hum::annotation {

namespace {

const char* prefixOf(AnnotationKind kind) {
    switch (kind) {
        case AnnotationKind::Picture: return "picture-";
        case AnnotationKind::Video: return "video-";
        case AnnotationKind::Note: break;
    }
    return "note-";
}

std::string parentPod(const std::string& pod) {
    const auto slash = pod.rfind('/');
    return slash == std::string::npos ? std::string() : pod.substr(0, slash);
}

bool isUtf8Continuation(unsigned char c) { return (c & 0xc0) == 0x80; }

}

std::string nextId(const List& list, AnnotationKind kind) {
    const std::string prefix = prefixOf(kind);
    long highest = 0;
    for (const auto& a : list) {
        if (a.id.rfind(prefix, 0) != 0) continue;
        const auto digits = a.id.substr(prefix.size());
        if (digits.empty() || digits.size() > 9
            || !std::all_of(digits.begin(), digits.end(), [](char c) { return c >= '0' && c <= '9'; }))
            continue;
        highest = std::max(highest, std::strtol(digits.c_str(), nullptr, 10));
    }
    return prefix + std::to_string(highest + 1);
}

AnnotationModel* find(List& list, const std::string& id) {
    for (auto& a : list)
        if (a.id == id) return &a;
    return nullptr;
}

const AnnotationModel* find(const List& list, const std::string& id) {
    for (const auto& a : list)
        if (a.id == id) return &a;
    return nullptr;
}

void movePod(List& list, const std::string& from, const std::string& to) {
    if (from.empty()) return;
    for (auto& a : list) {
        if (a.pod == from) {
            a.pod = to;
        } else if (a.pod.size() > from.size() && a.pod.compare(0, from.size(), from) == 0
                   && a.pod[from.size()] == '/') {
            const auto rest = a.pod.substr(from.size() + 1);
            a.pod = to.empty() ? rest : to + "/" + rest;
        }
    }
}

void erasePod(List& list, const std::string& pod) {
    if (pod.empty()) return;
    list.erase(std::remove_if(list.begin(), list.end(),
                              [&](const AnnotationModel& a) {
                                  return a.pod == pod
                                         || (a.pod.size() > pod.size() && a.pod.compare(0, pod.size(), pod) == 0
                                             && a.pod[pod.size()] == '/');
                              }),
               list.end());
}

void rehomeOrphans(List& list, const std::function<bool(const std::string&)>& podExists) {
    for (auto& a : list)
        while (!a.pod.empty() && !podExists(a.pod)) a.pod = parentPod(a.pod);
}

void fillAlone(List& list, const std::string& id) {
    const auto* filled = find(list, id);
    if (filled == nullptr || !filled->fillsWindow()) return;
    const auto pod = filled->pod;
    for (auto& a : list)
        if (a.id != id && a.pod == pod) a.fill = false;
    list.erase(std::remove_if(list.begin(), list.end(),
                              [&](const AnnotationModel& a) { return a.id != id && a.pod == pod && a.isVideo(); }),
               list.end());
}

void oneFillPerPod(List& list) {
    std::set<std::string> filled;
    std::set<std::string> extraVideos;
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        if (!it->fillsWindow() || filled.insert(it->pod).second) continue;
        if (it->isVideo()) extraVideos.insert(it->id);
        else it->fill = false;
    }
    list.erase(std::remove_if(list.begin(), list.end(),
                              [&](const AnnotationModel& a) { return extraVideos.count(a.id) != 0; }),
               list.end());
}

void renameSource(List& list, const std::string& from, const std::string& to) {
    for (auto& a : list)
        if (a.isVideo() && a.source == from) a.source = to;
}

int dropVideosWithout(List& list, const std::function<bool(const std::string&)>& nodeExists) {
    const auto before = list.size();
    list.erase(std::remove_if(list.begin(), list.end(),
                              [&](const AnnotationModel& a) { return a.isVideo() && !nodeExists(a.source); }),
               list.end());
    return (int) (before - list.size());
}

bool restack(List& list, const std::string& id, bool front) {
    const auto it = std::find_if(list.begin(), list.end(), [&](const AnnotationModel& a) { return a.id == id; });
    if (it == list.end()) return false;
    auto moved = std::move(*it);
    moved.front = front;
    list.erase(it);
    if (front) list.push_back(std::move(moved));
    else list.insert(list.begin(), std::move(moved));
    return true;
}

std::string clampText(const std::string& text) {
    std::size_t chars = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (isUtf8Continuation((unsigned char) text[i])) continue;
        if (chars == kNoteMaxChars) return text.substr(0, i);
        ++chars;
    }
    return text;
}

std::string colourRole(const std::string& name) {
    for (const auto* role : kColourRoles)
        if (name == role) return name;
    return kPlain;
}

std::pair<int, int> fitSize(int width, int height, int maxSide) {
    if (width <= 0 || height <= 0 || maxSide <= 0) return {0, 0};
    const int longest = std::max(width, height);
    if (longest <= maxSide) return {width, height};
    const double scale = (double) maxSide / (double) longest;
    return {std::max(1, (int) std::lround(width * scale)), std::max(1, (int) std::lround(height * scale))};
}

void normalise(AnnotationModel& a) {
    a.x = std::clamp(a.x, -kPlaceLimit, kPlaceLimit);
    a.y = std::clamp(a.y, -kPlaceLimit, kPlaceLimit);
    a.colour = colourRole(a.colour);
    a.opacity = std::isfinite(a.opacity) ? std::clamp(a.opacity, 0.05, 1.0) : 1.0;
    if (!a.isVideo()) a.source.clear();
    if (a.isNote()) {
        a.w = a.w <= 0 ? kNoteDefaultWidth : std::clamp(a.w, kNoteMinWidth, kNoteMaxWidth);
        a.h = std::clamp(a.h, 0, kNoteMaxHeight);
        a.text = clampText(a.text);
        a.imageBase64 = std::string();
        a.fill = false;
        a.blur = PictureBlur::None;
    } else if (a.isVideo()) {
        a.x = a.y = a.w = a.h = 0;
        a.text.clear();
        a.imageBase64 = std::string();
        a.fill = true;
        a.locked = false;
        a.front = false;
    } else {
        a.w = std::clamp(a.w, kPictureMinSide, kPictureMaxSide);
        a.h = std::clamp(a.h, kPictureMinSide, kPictureMaxSide);
        a.text.clear();
    }
}

}

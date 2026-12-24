// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <charconv>
#include <cmath>
#include <cstddef>
#include <string>
#include <system_error>
#include <vector>

#include "io/PatchDocument.h"

namespace hum::windowfloat {

inline bool fillsDisplay(int screen, int displays) { return screen >= 1 && screen <= displays; }

inline bool staysAbove(int screen, int displays, bool keepOnTop) {
    return fillsDisplay(screen, displays) || keepOnTop;
}

inline bool reopensOnLoad(int screen) { return screen >= 1; }

struct DisplaySize {
    int width = 0;
    int height = 0;
    double scale = 0.0;
    bool known() const { return width > 0 && height > 0 && scale > 0.0; }
};

inline bool sameDisplay(const DisplaySize& a, const DisplaySize& b) {
    return a.width == b.width && a.height == b.height && std::abs(a.scale - b.scale) < 0.01;
}

inline std::string displaySizeText(const DisplaySize& d) {
    if (!d.known()) return {};
    const int hundredths = (int) std::lround(d.scale * 100.0);
    std::string text = std::to_string(d.width) + "x" + std::to_string(d.height) + "@" + std::to_string(hundredths / 100);
    if (const int part = hundredths % 100; part != 0)
        text += part % 10 == 0 ? "." + std::to_string(part / 10) : (part < 10 ? ".0" : ".") + std::to_string(part);
    return text;
}

inline int readCount(const std::string& text, std::size_t& at) {
    int value = 0;
    const auto read = std::from_chars(text.data() + at, text.data() + text.size(), value);
    if (read.ec != std::errc() || value < 0) return -1;
    at = (std::size_t) (read.ptr - text.data());
    return value;
}

inline bool skipMark(const std::string& text, std::size_t& at, char mark) {
    if (at >= text.size() || text[at] != mark) return false;
    ++at;
    return true;
}

inline DisplaySize displaySizeFrom(const std::string& text) {
    std::size_t at = 0;
    const int width = readCount(text, at);
    if (width <= 0 || !skipMark(text, at, 'x')) return {};
    const int height = readCount(text, at);
    if (height <= 0 || !skipMark(text, at, '@')) return {};
    const int whole = readCount(text, at);
    if (whole < 0) return {};
    int hundredths = 0;
    if (skipMark(text, at, '.')) {
        const std::size_t from = at;
        const int digits = readCount(text, at);
        const std::size_t count = at - from;
        if (digits < 0 || count < 1 || count > 2) return {};
        hundredths = count == 1 ? digits * 10 : digits;
    }
    if (at != text.size()) return {};
    return {width, height, whole + hundredths / 100.0};
}

inline int displayFor(int saved, const DisplaySize& remembered, const std::vector<DisplaySize>& displays) {
    const int count = (int) displays.size();
    if (saved < 1) return 0;
    if (!remembered.known()) return saved <= count ? saved : 0;
    if (saved <= count && sameDisplay(displays[(std::size_t) saved - 1], remembered)) return saved;
    for (int i = 0; i < count; ++i)
        if (sameDisplay(displays[(std::size_t) i], remembered)) return i + 1;
    return 0;
}

struct Redirect {
    int from = 0;
    int to = 0;
};

inline Redirect keptRedirect(const Redirect& redirect, int wanted) {
    return redirect.from > 0 && wanted != redirect.from ? Redirect{} : redirect;
}

inline int effectiveScreen(int screen, int displays, const Redirect& redirect) {
    if (redirect.from > 0 && screen == redirect.from) screen = redirect.to;
    return fillsDisplay(screen, displays) ? screen : 0;
}

inline Redirect reopenedOn(int saved, int shown, int home) {
    return {saved, home > 0 && shown == home ? 0 : shown};
}

inline bool remembersChoice(int seenScreen, int wanted, const Redirect& redirect) {
    return seenScreen < 0 ? redirect.from == 0 : wanted != seenScreen;
}

inline std::vector<std::string> outputsToReopen(const PatchDocumentModel& model,
                                                const char* screenParam) {
    std::vector<std::string> out;
    for (const auto& cm : model.organisms)
        for (const auto& p : cm.properties)
            if (p.name == screenParam && reopensOnLoad((int) p.value)) out.push_back(cm.name);
    return out;
}

}

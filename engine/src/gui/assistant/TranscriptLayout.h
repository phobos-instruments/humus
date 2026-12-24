// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cstddef>
#include <set>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/assistant/TranscriptLines.h"

namespace hum::transcript {

struct Room {
    static constexpr float kPad = 14.0f;
    static constexpr float kGutter = 10.0f;
    static constexpr float kGap = 12.0f;
    static constexpr float kStepGap = 3.0f;
    static constexpr float kFoldH = 20.0f;
    static constexpr float kStepIndent = 18.0f;
    static constexpr float kYouShare = 0.82f;
    static constexpr float kChipPad = 7.0f;
    static constexpr float kCardPad = 9.0f;
    static constexpr float kRadius = 10.0f;
    static constexpr float kCardRadius = 6.0f;
    static constexpr float kMinInner = 80.0f;
};

inline std::vector<Fold> foldsOf(const std::vector<Say>& says, const std::set<int>& open, bool working) {
    std::vector<Fold> out;
    for (int i = 0; i < (int) says.size(); ++i) {
        const auto voice = says[(size_t) i].voice;
        if (!step(voice)) continue;
        if (out.empty() || out.back().last != i - 1) out.push_back({i, i});
        out.back().last = i;
        if (voice == Voice::StepError) ++out.back().failed;
    }
    for (auto& f : out) {
        f.open = open.count(f.first) != 0;
        f.live = working && f.last == (int) says.size() - 1;
    }
    return out;
}

inline float measuredWidth(const std::vector<Line>& lines) {
    float right = 0.0f;
    for (const auto& line : lines)
        for (int i = 0; i < line.layout.getNumLines(); ++i)
            right = std::max(right, line.layout.getLine(i).getLineBoundsX().getEnd());
    return right;
}

inline float wrapLines(std::vector<Line>& lines, float wrap) {
    float at = 0.0f;
    for (auto& line : lines) {
        line.layout = {};
        line.layout.createLayout(line.attr, wrap);
        line.height = line.layout.getHeight();
        at += line.gap;
        line.at = {0.0f, at};
        at += line.height;
    }
    return at;
}

inline void shiftLines(std::vector<Line>& lines, juce::Point<float> by) {
    for (auto& line : lines) line.at += by;
}

inline bool carded(const Say& s) { return s.voice == Voice::Outcome && s.lines.size() > 1; }

inline float placeSay(Say& s, float left, float inner, float y) {
    using R = Room;
    s.top = y;
    s.hidden = false;
    s.box = {};
    if (s.voice == Voice::You) {
        const float text = wrapLines(s.lines, inner * R::kYouShare - 2.0f * R::kGutter);
        const float wide = measuredWidth(s.lines) + 2.0f * R::kGutter;
        const float pad = R::kGutter * 0.6f;
        s.box = {left + inner - wide, y, wide, text + 2.0f * pad};
        shiftLines(s.lines, {s.box.getX() + R::kGutter, y + pad});
    } else if (s.voice == Voice::Error || carded(s)) {
        const float inset = s.voice == Voice::Error ? R::kGutter : R::kCardPad;
        const float pad = inset * 0.7f;
        const float text = wrapLines(s.lines, inner - 2.0f * inset);
        s.box = {left, y, inner, text + 2.0f * pad};
        shiftLines(s.lines, {left + inset, y + pad});
    } else if (s.voice == Voice::Skill) {
        const float text = wrapLines(s.lines, inner - 2.0f * R::kChipPad);
        s.box = {left, y, measuredWidth(s.lines) + 2.0f * R::kChipPad, text + 4.0f};
        shiftLines(s.lines, {left + R::kChipPad, y + 2.0f});
    } else {
        wrapLines(s.lines, inner);
        shiftLines(s.lines, {left, y});
    }
    s.height = s.box.isEmpty() ? (s.lines.empty() ? 0.0f : s.lines.back().at.y + s.lines.back().height - y) : s.box.getHeight();
    return s.height;
}

inline float layOut(std::vector<Say>& says, std::vector<Fold>& folds, float width) {
    using R = Room;
    const float inner = std::max(R::kMinInner, width - 2.0f * R::kPad);
    float y = R::kPad;
    std::size_t f = 0;
    for (int i = 0; i < (int) says.size(); ++i) {
        auto& s = says[(size_t) i];
        if (!step(s.voice)) {
            y += placeSay(s, R::kPad, inner, y) + R::kGap;
            continue;
        }
        while (f < folds.size() && folds[f].last < i) ++f;
        auto& fold = folds[f];
        if (i == fold.first) {
            fold.row = {R::kPad, y, inner, R::kFoldH};
            y += R::kFoldH;
        }
        if (fold.open) y += placeSay(s, R::kPad + R::kStepIndent, inner - R::kStepIndent, y) + R::kStepGap;
        else {
            s.hidden = true;
            s.top = fold.row.getY();
            s.height = 0.0f;
            s.box = {};
        }
        if (i == fold.last) y += R::kGap - (fold.open ? R::kStepGap : 0.0f);
    }
    return y + R::kPad - R::kGap;
}

}

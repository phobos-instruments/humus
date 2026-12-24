// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <vector>

#include <juce_graphics/juce_graphics.h>

#include "core/annotations/Annotation.h"

namespace hum::notetext {

inline juce::Font font(NoteSize size) {
    switch (size) {
        case NoteSize::Heading: return juce::Font(juce::FontOptions(20.0f, juce::Font::bold));
        case NoteSize::Title: return juce::Font(juce::FontOptions(30.0f, juce::Font::bold));
        case NoteSize::Body: break;
    }
    return juce::Font(juce::FontOptions(14.0f));
}

inline int padding(bool card) { return card ? 10 : 6; }

inline float textWidth(const AnnotationModel& a) { return (float) std::max(1, a.w - 2 * padding(a.card)); }

inline juce::Justification justification(NoteAlign align) {
    switch (align) {
        case NoteAlign::Centre: return juce::Justification::centredTop;
        case NoteAlign::Right: return juce::Justification::topRight;
        case NoteAlign::Left: break;
    }
    return juce::Justification::topLeft;
}

inline constexpr juce::juce_wchar kSoftBreak = '\r';

inline juce::String breakLongWords(const juce::String& text, const juce::Font& f, float width, float lead = 0.0f,
                                   juce::juce_wchar mark = '\n') {
    const float room = std::max(1.0f, width - 1.0f);
    const float widestChar = f.getHeight() * 1.5f;
    std::vector<juce::juce_wchar> in;
    for (auto p = text.getCharPointer(); !p.isEmpty();) in.push_back(p.getAndAdvance());
    std::map<juce::juce_wchar, float> advances;
    auto advance = [&](juce::juce_wchar c) {
        auto [at, fresh] = advances.try_emplace(c, 0.0f);
        if (fresh) at->second = juce::GlyphArrangement::getStringWidth(f, juce::String::charToString(c));
        return at->second;
    };
    std::vector<juce::juce_wchar> out;
    out.reserve(in.size() + in.size() / 8);
    for (std::size_t i = 0; i < in.size();) {
        if (juce::CharacterFunctions::isWhitespace(in[i])) {
            out.push_back(in[i++]);
            lead = 0.0f;
            continue;
        }
        std::size_t end = i;
        while (end < in.size() && !juce::CharacterFunctions::isWhitespace(in[end])) ++end;
        if (lead <= 0.0f && (float) (end - i) * widestChar <= room) {
            out.insert(out.end(), in.begin() + (std::ptrdiff_t) i, in.begin() + (std::ptrdiff_t) end);
            i = end;
            continue;
        }
        float x = lead;
        bool lineHasText = false;
        for (; i < end; ++i) {
            const float w = advance(in[i]);
            if (x + w > room && (lineHasText || x > 0.0f)) {
                out.push_back(mark);
                x = 0.0f;
                lineHasText = false;
            }
            out.push_back(in[i]);
            x += w;
            lineHasText = true;
        }
        lead = 0.0f;
    }
    out.push_back(0);
    return juce::String(juce::CharPointer_UTF32(reinterpret_cast<const juce::CharPointer_UTF32::CharType*>(out.data())));
}

inline juce::TextLayout layout(const AnnotationModel& a, juce::Colour colour) {
    juce::AttributedString s;
    s.setWordWrap(juce::AttributedString::byWord);
    s.setJustification(justification(a.align));
    s.append(breakLongWords(juce::String::fromUTF8(a.text.c_str()), font(a.size), textWidth(a)), font(a.size), colour);
    juce::TextLayout l;
    l.createLayout(s, textWidth(a));
    return l;
}

inline int heightOf(const AnnotationModel& a, const juce::TextLayout& l) {
    const int empty = (int) std::ceil(font(a.size).getHeight());
    const int lines = a.text.empty() ? empty : std::max(empty, (int) std::ceil(l.getHeight()));
    return lines + 2 * padding(a.card);
}

inline int height(const AnnotationModel& a) { return heightOf(a, layout(a, juce::Colours::black)); }

inline int boxHeight(const AnnotationModel& a) { return std::max(a.h, height(a)); }

}

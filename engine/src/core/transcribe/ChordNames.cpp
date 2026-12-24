// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/transcribe/ChordNames.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>

#include "hum/dsp/KeyEstimate.h"

namespace hum::transcribe {

namespace {

constexpr std::uint16_t kAllClasses = (1u << kPitchClasses) - 1u;

constexpr std::uint16_t shape(std::initializer_list<int> intervals) {
    std::uint16_t mask = 0;
    for (const int i : intervals) mask = (std::uint16_t) (mask | (1u << i));
    return mask;
}

struct Shape {
    std::uint16_t intervals;
    const char* suffix;
};

constexpr std::array<Shape, 21> kShapes{{
    {shape({0, 4, 7}), ""},          {shape({0, 3, 7}), "m"},          {shape({0, 3, 6}), "dim"},
    {shape({0, 4, 8}), "aug"},       {shape({0, 2, 7}), "sus2"},       {shape({0, 5, 7}), "sus4"},
    {shape({0, 7}), "5"},            {shape({0, 4, 7, 10}), "7"},      {shape({0, 4, 7, 11}), "maj7"},
    {shape({0, 3, 7, 10}), "m7"},    {shape({0, 3, 7, 11}), "mMaj7"},  {shape({0, 3, 6, 10}), "m7b5"},
    {shape({0, 3, 6, 9}), "dim7"},   {shape({0, 4, 7, 9}), "6"},       {shape({0, 3, 7, 9}), "m6"},
    {shape({0, 2, 4, 7}), "add9"},   {shape({0, 2, 3, 7}), "madd9"},   {shape({0, 5, 7, 10}), "7sus4"},
    {shape({0, 2, 4, 7, 10}), "9"},  {shape({0, 2, 4, 7, 11}), "maj9"}, {shape({0, 2, 3, 7, 10}), "m9"},
}};

std::uint16_t fromRoot(std::uint16_t classes, int root) {
    return (std::uint16_t) (((classes >> root) | (classes << (kPitchClasses - root))) & kAllClasses);
}

const char* suffixOf(std::uint16_t classes, int root) {
    if ((classes & (1u << root)) == 0) return nullptr;
    const auto intervals = fromRoot(classes, root);
    for (const auto& s : kShapes)
        if (s.intervals == intervals) return s.suffix;
    return nullptr;
}

}

std::uint16_t pitchClassesOf(const std::vector<int>& notes) {
    std::uint16_t classes = 0;
    for (const int n : notes)
        if (n >= 0) classes = (std::uint16_t) (classes | (1u << (n % kPitchClasses)));
    return classes;
}

int pitchClassCount(std::uint16_t classes) {
    int count = 0;
    for (int pc = 0; pc < kPitchClasses; ++pc) count += (classes >> pc) & 1u;
    return count;
}

std::string chordName(const std::vector<int>& notes) {
    if (notes.empty()) return {};
    const auto classes = pitchClassesOf(notes);
    const int bass = *std::min_element(notes.begin(), notes.end()) % kPitchClasses;
    if (const char* s = suffixOf(classes, bass)) return std::string(pitchClassName(bass)) + s;
    for (int root = 0; root < kPitchClasses; ++root)
        if (const char* s = suffixOf(classes, root))
            return std::string(pitchClassName(root)) + s + "/" + pitchClassName(bass);
    return {};
}

}

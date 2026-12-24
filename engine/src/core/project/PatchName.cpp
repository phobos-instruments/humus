// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/project/PatchName.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <string_view>

namespace hum::project {

namespace {

constexpr std::string_view kForbidden = "/\\:*?\"<>|";
constexpr std::array<std::string_view, 4> kDeviceNames{"CON", "PRN", "AUX", "NUL"};
constexpr std::array<std::string_view, 2> kNumberedDevices{"COM", "LPT"};
constexpr char32_t kFirstPrintable = 0x20, kDelete = 0x7f, kLastAscii = 0x7f;

struct Span {
    char32_t first, last;
};

constexpr std::array<Span, 11> kHiddenOrTurning{{
    {0x0080, 0x009F},
    {0x00AD, 0x00AD},
    {0x061C, 0x061C},
    {0x180E, 0x180E},
    {0x200B, 0x200B},
    {0x200E, 0x200F},
    {0x202A, 0x202E},
    {0x2060, 0x2064},
    {0x2066, 0x2069},
    {0xFEFF, 0xFEFF},
    {0xFFF9, 0xFFFB},
}};

constexpr std::array<unsigned char, 4> kLeadBits{0x7F, 0x1F, 0x0F, 0x07};
constexpr std::array<char32_t, 4> kSmallestOfLength{0x0, 0x80, 0x800, 0x10000};
constexpr char32_t kLastCodePoint = 0x10FFFF, kFirstSurrogate = 0xD800, kLastSurrogate = 0xDFFF;

int followers(unsigned char lead) {
    if (lead < 0x80) return 0;
    if ((lead & 0xE0) == 0xC0) return 1;
    if ((lead & 0xF0) == 0xE0) return 2;
    if ((lead & 0xF8) == 0xF0) return 3;
    return -1;
}

bool readCodePoint(std::string_view text, std::size_t& at, char32_t& out) {
    const int more = followers((unsigned char) text[at]);
    if (more < 0 || text.size() - at <= (std::size_t) more) return false;
    out = (unsigned char) text[at] & kLeadBits[(std::size_t) more];
    for (int i = 1; i <= more; ++i) {
        const auto c = (unsigned char) text[at + (std::size_t) i];
        if ((c & 0xC0) != 0x80) return false;
        out = (out << 6) | (c & 0x3F);
    }
    if (out < kSmallestOfLength[(std::size_t) more] || out > kLastCodePoint
        || (out >= kFirstSurrogate && out <= kLastSurrogate))
        return false;
    at += (std::size_t) more + 1;
    return true;
}

bool hiddenOrTurning(char32_t c) {
    return std::any_of(kHiddenOrTurning.begin(), kHiddenOrTurning.end(),
                       [c](const Span& s) { return c >= s.first && c <= s.last; });
}

std::string characterProblem(std::string_view name) {
    for (std::size_t at = 0; at < name.size();) {
        char32_t c = 0;
        if (!readCodePoint(name, at, c)) return "is not valid UTF-8";
        if (c < kFirstPrintable || c == kDelete) return "has a control character in it";
        if (c <= kLastAscii && kForbidden.find((char) c) != std::string_view::npos)
            return "can't contain any of / \\ : * ? \" < > |";
        if (hiddenOrTurning(c)) return "has an invisible or text-direction character in it";
    }
    return {};
}

std::string upper(std::string s) {
    for (auto& c : s) c = (char) std::toupper((unsigned char) c);
    return s;
}

bool isDeviceName(const std::string& name) {
    const auto stem = upper(name.substr(0, name.find('.')));
    if (std::find(kDeviceNames.begin(), kDeviceNames.end(), stem) != kDeviceNames.end()) return true;
    for (const auto prefix : kNumberedDevices)
        if (stem.size() == prefix.size() + 1 && stem.compare(0, prefix.size(), prefix) == 0
            && stem.back() >= '1' && stem.back() <= '9')
            return true;
    return false;
}

}

std::string patchNameProblem(const std::string& name) {
    if (name.empty()) return "is empty";
    if (name.size() > kMaxPatchNameBytes) return "is longer than " + std::to_string(kMaxPatchNameBytes) + " bytes";
    if (auto problem = characterProblem(name); !problem.empty()) return problem;
    if (name.front() == '.') return "can't start with a dot";
    if (name.front() == ' ' || name.back() == ' ' || name.back() == '.')
        return "can't start or end with a space, or end with a dot";
    if (isDeviceName(name)) return "is a name Windows keeps for a device";
    return {};
}

}

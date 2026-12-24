// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/Services.h"

#include <array>
#include <cctype>
#include <string>

namespace hum::integrations {

namespace {

constexpr std::array<std::pair<Service, std::string_view>, 4> kServices{{
    {Service::Get, "get"},
    {Service::Hear, "hear"},
    {Service::TextToText, "text-to-text"},
    {Service::TextToSound, "text-to-sound"},
}};
static_assert(kServices.size() == kAllServices.size());

constexpr std::array<std::pair<Want, std::string_view>, 3> kWants{{
    {Want::Any, "any"},
    {Want::Sound, "sound"},
    {Want::Video, "video"},
}};

constexpr int kNaturals[7] = {9, 11, 0, 2, 4, 5, 7};
constexpr double kNamedKeyConfidence = 1.0;
constexpr int kCamelotWheel = 12;

std::string_view trimmed(std::string_view s) {
    while (!s.empty() && std::isspace((unsigned char) s.front())) s.remove_prefix(1);
    while (!s.empty() && std::isspace((unsigned char) s.back())) s.remove_suffix(1);
    return s;
}

std::string lowered(std::string_view s) {
    std::string out(s);
    for (auto& c : out) c = (char) std::tolower((unsigned char) c);
    return out;
}

KeyEstimate keyOf(int pitchClass, bool major) {
    KeyEstimate k;
    k.pitchClass = ((pitchClass % kPitchClasses) + kPitchClasses) % kPitchClasses;
    k.major = major;
    k.confidence = kNamedKeyConfidence;
    k.name = std::string(pitchClassName(k.pitchClass)) + (major ? " major" : " minor");
    k.camelot = major ? keyestimate::kCamelotMajor[k.pitchClass] : keyestimate::kCamelotMinor[k.pitchClass];
    return k;
}

std::optional<KeyEstimate> fromCamelot(std::string_view s) {
    if (s.size() < 2 || s.size() > 3) return std::nullopt;
    const char side = (char) std::toupper((unsigned char) s.back());
    if (side != 'A' && side != 'B') return std::nullopt;
    int number = 0;
    for (char c : s.substr(0, s.size() - 1)) {
        if (!std::isdigit((unsigned char) c)) return std::nullopt;
        number = number * 10 + (c - '0');
    }
    if (number < 1 || number > kCamelotWheel) return std::nullopt;
    const bool major = side == 'B';
    for (int pc = 0; pc < kPitchClasses; ++pc)
        if (camelotNumber(pc, major) == number) return keyOf(pc, major);
    return std::nullopt;
}

std::optional<bool> modeNamed(std::string_view rest) {
    const auto mode = lowered(trimmed(rest));
    if (mode.empty() || mode == "maj" || mode == "major") return true;
    if (mode == "m" || mode == "min" || mode == "minor") return false;
    return std::nullopt;
}

}

std::string_view serviceName(Service service) {
    for (const auto& [s, name] : kServices)
        if (s == service) return name;
    return {};
}

std::optional<Service> serviceNamed(std::string_view name) {
    for (const auto& [s, n] : kServices)
        if (n == name) return s;
    return std::nullopt;
}

std::string_view wantName(Want want) {
    for (const auto& [w, name] : kWants)
        if (w == want) return name;
    return {};
}

std::optional<Want> wantNamed(std::string_view name) {
    for (const auto& [w, n] : kWants)
        if (n == name) return w;
    return std::nullopt;
}

bool tempoPlausible(double bpm) { return bpm >= kSlowestHeardBpm && bpm <= kFastestHeardBpm; }

KeyEstimate keyNamed(std::string_view text) {
    const auto s = trimmed(text);
    if (s.empty()) return {};
    if (std::isdigit((unsigned char) s.front())) return fromCamelot(s).value_or(KeyEstimate{});
    const char letter = (char) std::toupper((unsigned char) s.front());
    if (letter < 'A' || letter > 'G') return {};
    int pc = kNaturals[letter - 'A'];
    auto rest = s.substr(1);
    if (!rest.empty() && rest.front() == '#') {
        ++pc;
        rest.remove_prefix(1);
    } else if (!rest.empty() && rest.front() == 'b') {
        --pc;
        rest.remove_prefix(1);
    }
    const auto major = modeNamed(rest);
    if (!major) return {};
    return keyOf(pc, *major);
}

}

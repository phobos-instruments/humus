// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace hum::harness {

enum class Plays { Nothing, Notes, Steps, EmptySteps, Itself, NotAnInstrument };

struct BoxFact {
    std::string name;
    std::string className;
    std::string category;
    std::string kind;
    bool isOutput = false;
    bool heard = false;
    Plays plays = Plays::NotAnInstrument;
    std::vector<std::string> soundFrom;
    std::vector<std::string> playedBy;
};

struct PatchFacts {
    double tempo = 120.0;
    int beatsPerBar = 4;
    bool playing = false;
    std::vector<BoxFact> boxes;
    std::string selected;
};

inline constexpr std::size_t kMostCardBoxes = 40;
inline constexpr std::size_t kMostKindWords = 5;
inline constexpr const char* kAskedMark = "\n\nThe person asks: ";

std::string kindOf(const std::string& blurb);
std::string stateCard(const PatchFacts& facts);
std::string withCard(const std::string& card, const std::string& request);
std::string withoutCard(const std::string& message);

}

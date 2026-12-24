// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/integrations/Services.h"
#include "core/json/Json.h"

namespace hum::integrations {

enum class Kind { Text, Sound, Picture, Video };

struct Pair {
    Kind from = Kind::Text;
    Kind to = Kind::Text;
};

std::optional<Pair> pairOf(Service service);
bool isPair(Service service);
bool answersFiles(Service service);
bool takesFiles(Service service);

inline constexpr const char* kHintInstructions = "instructions";
inline constexpr const char* kHintSeconds = "seconds";
inline constexpr const char* kHintLyrics = "lyrics";
inline constexpr const char* kHintTempo = "tempo";
inline constexpr const char* kHintKey = "key";
inline constexpr const char* kHintSeed = "seed";
inline constexpr const char* kHintCount = "count";

std::vector<std::string_view> hintsOf(Service service);
bool knownHint(Service service, std::string_view hint);

struct Ask {
    Service service = Service::TextToText;
    std::string text;
    std::vector<std::string> files;
    json::Value hints;
    std::string folder;
};

struct Answer {
    std::string text;
    std::vector<std::string> files;
    Failure failure = Failure::None;
    std::string detail;
    bool ok() const { return failure == Failure::None; }
};

Answer failedAnswer(Failure failure, std::string detail = {});

Ask foldUndeclared(const Ask& ask, const std::vector<std::string>& declared);

enum class Readiness { Ready, NotAnswering, NoProgram, NeedsKey, NoModel, Off, Failed };

struct State {
    Readiness readiness = Readiness::Ready;
    std::string detail;
};

std::string_view readinessName(Readiness readiness);
std::optional<Readiness> readinessNamed(std::string_view name);

using AskProgress = std::function<void(double fraction, const std::string& message)>;
using AskDone = std::function<void(Answer)>;
using StopAsk = std::function<void()>;
using StateDone = std::function<void(State)>;

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "hum/dsp/BeatEstimate.h"
#include "hum/dsp/KeyEstimate.h"

namespace hum::integrations {

enum class Service { Get, Hear, TextToText, TextToSound };
inline constexpr std::array<Service, 4> kAllServices{Service::Get, Service::Hear, Service::TextToText, Service::TextToSound};
enum class Want { Any, Sound, Video };

std::string_view serviceName(Service service);
std::optional<Service> serviceNamed(std::string_view name);
std::string_view wantName(Want want);
std::optional<Want> wantNamed(std::string_view name);

enum class Failure {
    None,
    NotOffered,
    BadLink,
    NoProgram,
    DidNotStart,
    TimedOut,
    Stopped,
    TooMuchOutput,
    ProgramFailed,
    NoResult,
    OutsideFolder,
};

struct GetRequest {
    std::string link;
    Want want = Want::Sound;
    std::string folder;
};

struct GetResult {
    std::string file;
    Failure failure = Failure::None;
    std::string detail;
    bool ok() const { return failure == Failure::None && !file.empty(); }
};

struct HeldSound {
    const float* const* channels = nullptr;
    int channelCount = 0;
    std::int64_t frames = 0;
    double sampleRate = 0.0;
    bool present() const { return channels != nullptr && channelCount > 0 && frames > 0 && sampleRate > 0.0; }
};

struct HearRequest {
    std::string file;
    HeldSound sound;
    bool beat = true;
    bool key = true;
};

struct HearResult {
    BeatEstimate beat {0.0, 0, 0.0};
    KeyEstimate key;
    Failure failure = Failure::None;
    std::string detail;
    bool ok() const { return failure == Failure::None; }
    bool heardBeat() const { return beat.confidence > 0.0; }
    bool heardKey() const { return key.pitchClass >= 0; }
};

inline constexpr double kSlowestHeardBpm = 20.0;
inline constexpr double kFastestHeardBpm = 300.0;

bool tempoPlausible(double bpm);
KeyEstimate keyNamed(std::string_view text);

}

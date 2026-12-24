// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <string>

#include "Setlist/SetlistSize.h"

namespace hum::setlist {

inline constexpr std::array<const char*, kMaxSongs> kSongParams{
    "Song1", "Song2", "Song3", "Song4", "Song5", "Song6", "Song7", "Song8",
    "Song9", "Song10", "Song11", "Song12", "Song13", "Song14", "Song15", "Song16"};
inline constexpr std::array<const char*, kMaxSongs> kTempoParams{
    "Tempo1", "Tempo2", "Tempo3", "Tempo4", "Tempo5", "Tempo6", "Tempo7", "Tempo8",
    "Tempo9", "Tempo10", "Tempo11", "Tempo12", "Tempo13", "Tempo14", "Tempo15", "Tempo16"};
inline constexpr std::array<const char*, kMaxSongs> kTempoClipParams{
    "TempoClip1", "TempoClip2", "TempoClip3", "TempoClip4", "TempoClip5", "TempoClip6", "TempoClip7", "TempoClip8",
    "TempoClip9", "TempoClip10", "TempoClip11", "TempoClip12", "TempoClip13", "TempoClip14", "TempoClip15", "TempoClip16"};
inline constexpr std::array<const char*, kMaxSongs> kStopRowParams{
    "StopRow1", "StopRow2", "StopRow3", "StopRow4", "StopRow5", "StopRow6", "StopRow7", "StopRow8",
    "StopRow9", "StopRow10", "StopRow11", "StopRow12", "StopRow13", "StopRow14", "StopRow15", "StopRow16"};
inline constexpr std::array<const char*, kMaxStems> kStopColumnParams{
    "StopColumn1", "StopColumn2", "StopColumn3", "StopColumn4", "StopColumn5", "StopColumn6", "StopColumn7", "StopColumn8"};
inline constexpr const char* kControllerParam = "Controller";

inline std::string fileParam(int song, int stem) {
    return "File" + std::to_string(song + 1) + std::to_string(stem + 1);
}

inline std::string playParam(int song, int stem) {
    return "Play" + std::to_string(song + 1) + std::to_string(stem + 1);
}

inline std::string loopStartParam(int song, int stem) {
    return "LoopStart" + std::to_string(song + 1) + std::to_string(stem + 1);
}

inline std::string loopBeatsParam(int song, int stem) {
    return "LoopBeats" + std::to_string(song + 1) + std::to_string(stem + 1);
}

struct SlotNames {
    std::string play, loopStart, loopBeats;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <cctype>
#include <string>
#include <string_view>

namespace hum::videofiles {

inline constexpr std::array<std::string_view, 4> kSystemPlays{".mov", ".mp4", ".m4v", ".avi"};
inline constexpr std::array<std::string_view, 10> kDecoderPlays{".mkv", ".webm", ".wmv", ".asf", ".flv", ".ogv",
                                                                ".mpg", ".mpeg", ".ts", ".vob"};
inline constexpr std::string_view kGif = ".gif";

inline std::string extensionOf(std::string_view path) {
    const auto slash = path.find_last_of("/\\");
    const auto name = slash == std::string_view::npos ? path : path.substr(slash + 1);
    const auto dot = name.find_last_of('.');
    if (dot == std::string_view::npos || dot == 0) return {};
    std::string ext(name.substr(dot));
    for (auto& c : ext) c = (char) std::tolower((unsigned char) c);
    return ext;
}

bool gifPlays();
bool isVideoPath(std::string_view path);

inline std::string patterns(bool withDecoder) {
    std::string out;
    auto add = [&out](std::string_view e) {
        if (!out.empty()) out += ';';
        out += '*';
        out += e;
    };
    for (const auto e : kSystemPlays) add(e);
    if (withDecoder) {
        for (const auto e : kDecoderPlays) add(e);
        add(kGif);
    }
    return out;
}

}

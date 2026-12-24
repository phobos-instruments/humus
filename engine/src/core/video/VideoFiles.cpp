// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/video/VideoFiles.h"

#ifndef HUM_FFMPEG_READS_GIF
#error "HUM_FFMPEG_READS_GIF comes from Ffmpeg.cmake, which knows whether this build carries FFmpeg"
#endif

namespace hum::videofiles {

bool gifPlays() { return HUM_FFMPEG_READS_GIF != 0; }

bool isVideoPath(std::string_view path) {
    const auto ext = extensionOf(path);
    for (const auto e : kSystemPlays)
        if (ext == e) return true;
    for (const auto e : kDecoderPlays)
        if (ext == e) return true;
    return ext == kGif && gifPlays();
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#if defined(__APPLE__)
#include <CoreVideo/CoreVideo.h>
#endif
#include "hum/caps/Video.h"

namespace hum {
namespace framesample {

struct View {
    int w = 0, h = 0, strideBytes = 0, pixelBytes = 4;
    const std::uint8_t* base = nullptr;
    int rOff = 0, bOff = 2;
};

inline View viewOf(const VideoFrameSink::Picture& src) {
    View v;
    v.w = src.width;
    v.h = src.height;
    v.base = src.pixels;
    v.strideBytes = src.width * 4;
    v.rOff = src.bgra ? 2 : 0;
    v.bOff = src.bgra ? 0 : 2;
    return v;
}

#if defined(__APPLE__)
class NativeLock {
public:
    explicit NativeLock(const VideoFrameSink::Picture& src) {
        if (src.native == nullptr) return;
        pb_ = (CVPixelBufferRef) src.native;
        if (CVPixelBufferLockBaseAddress(pb_, kCVPixelBufferLock_ReadOnly)
            != kCVReturnSuccess) {
            pb_ = nullptr;
            return;
        }
        view.w = (int) CVPixelBufferGetWidth(pb_);
        view.h = (int) CVPixelBufferGetHeight(pb_);
        view.strideBytes = (int) CVPixelBufferGetBytesPerRow(pb_);
        view.base = (const std::uint8_t*) CVPixelBufferGetBaseAddress(pb_);
        view.rOff = 2;
        view.bOff = 0;
    }
    ~NativeLock() {
        if (pb_ != nullptr)
            CVPixelBufferUnlockBaseAddress(pb_, kCVPixelBufferLock_ReadOnly);
    }
    View view;

private:
    CVPixelBufferRef pb_ = nullptr;
};
#else
class NativeLock {
public:
    explicit NativeLock(const VideoFrameSink::Picture&) {}
    View view;
};
#endif

}
}

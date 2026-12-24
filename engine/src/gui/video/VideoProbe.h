// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <memory>

#include <juce_core/juce_core.h>

#include "core/app/AppPaths.h"
#include "core/video/HapFile.h"
#include "core/video/VideoFiles.h"
#include "gui/video/VideoLayer.h"

namespace hum {

inline bool isVideoFile(const juce::File& f) {
    return videofiles::isVideoPath(pathOf(f));
}

inline double probeVideoSeconds(const juce::File& f, int waitMs = 1500) {
    if (const auto vid = hap::open(f); vid.ok && vid.fps > 0.0)
        return (double) vid.samples.size() / vid.fps;
    if (const double s = VideoLayer::probeLengthSeconds(f); s > 0.0) return s;
    auto layer = VideoLayer::create();
    if (layer == nullptr) return 0.0;
    layer->setPaused(true);
    layer->load(f.getFullPathName());
    const auto until = juce::Time::getMillisecondCounter() + (juce::uint32) waitMs;
    while (juce::Time::getMillisecondCounter() < until) {
        if (const double s = layer->lengthSeconds(); s > 0.0) return s;
        juce::Thread::sleep(10);
    }
    return layer->lengthSeconds();
}

}

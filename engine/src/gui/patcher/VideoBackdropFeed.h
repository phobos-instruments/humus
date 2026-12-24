// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <juce_graphics/juce_graphics.h>

#include "core/annotations/Annotation.h"

namespace hum {

class VideoBackdropFeed {
public:
    static constexpr int kMinWidth = 320;
    static constexpr int kMaxWidth = 1280;

    VideoBackdropFeed() = default;
    ~VideoBackdropFeed() { follow({}, 0); }
    VideoBackdropFeed(const VideoBackdropFeed&) = delete;
    VideoBackdropFeed& operator=(const VideoBackdropFeed&) = delete;

    static int widthFor(PictureBlur blur, int viewWidth);
    void follow(const std::string& key, int width);
    bool poll(double opacity, PictureBlur blur, juce::Colour ground);
    const juce::Image& frame() const { return frame_; }
    const std::string& following() const { return key_; }

private:
    void make(double opacity, PictureBlur blur, juce::Colour ground);

    std::string key_;
    int width_ = 0;
    unsigned generation_ = 0;
    int rawW_ = 0, rawH_ = 0;
    std::vector<std::uint8_t> raw_;
    juce::Image frame_;
    double madeOpacity_ = -1.0;
    PictureBlur madeBlur_ = PictureBlur::None;
    juce::Colour madeGround_;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/VideoBackdropFeed.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "gui/patcher/PictureBlurring.h"
#include "gui/video/VideoPreviewStore.h"

namespace hum {

int VideoBackdropFeed::widthFor(PictureBlur blur, int viewWidth) {
    if (blur != PictureBlur::None) return blurring::kSide;
    return std::clamp(viewWidth, kMinWidth, kMaxWidth);
}

void VideoBackdropFeed::follow(const std::string& key, int width) {
    if (key == key_ && width == width_) return;
    auto& store = VideoPreviewStore::instance();
    if (!key_.empty()) {
        store.wantWidth(key_, width_, false);
        store.want(key_, false);
    }
    const bool sameSource = key == key_;
    key_ = key;
    width_ = key.empty() ? 0 : width;
    if (!key_.empty()) {
        store.want(key_, true);
        store.wantWidth(key_, width_, true);
    }
    if (sameSource) return;
    generation_ = 0;
    raw_.clear();
    rawW_ = rawH_ = 0;
    frame_ = {};
}

bool VideoBackdropFeed::poll(double opacity, PictureBlur blur, juce::Colour ground) {
    if (key_.empty()) return false;
    int w = 0, h = 0;
    if (VideoPreviewStore::instance().takeRaw(key_, generation_, w, h, raw_)) {
        rawW_ = w;
        rawH_ = h;
        if (raw_.empty()) return false;
        make(opacity, blur, ground);
        return true;
    }
    if (raw_.empty() || (opacity == madeOpacity_ && blur == madeBlur_ && ground == madeGround_)) return false;
    make(opacity, blur, ground);
    return true;
}

void VideoBackdropFeed::make(double opacity, PictureBlur blur, juce::Colour ground) {
    madeOpacity_ = opacity;
    madeBlur_ = blur;
    madeGround_ = ground;
    if (rawW_ <= 0 || rawH_ <= 0 || raw_.size() < (std::size_t) rawW_ * (std::size_t) rawH_ * 4u) {
        frame_ = {};
        return;
    }
    const int keep = juce::jlimit(0, 256, juce::roundToInt(opacity * 256.0));
    const int gr = ground.getRed() * (256 - keep), gg = ground.getGreen() * (256 - keep), gb = ground.getBlue() * (256 - keep);
    juce::Image image(juce::Image::RGB, rawW_, rawH_, false);
    {
        const juce::Image::BitmapData bd(image, juce::Image::BitmapData::writeOnly);
        const bool packed = bd.pixelFormat == juce::Image::RGB;
        for (int y = 0; y < rawH_; ++y) {
            const std::uint8_t* src = raw_.data() + (std::size_t) y * (std::size_t) rawW_ * 4u;
            for (int x = 0; x < rawW_; ++x, src += 4) {
                const auto r = (juce::uint8) ((src[0] * keep + gr) >> 8);
                const auto g = (juce::uint8) ((src[1] * keep + gg) >> 8);
                const auto b = (juce::uint8) ((src[2] * keep + gb) >> 8);
                if (packed) ((juce::PixelRGB*) bd.getPixelPointer(x, y))->setARGB(255, r, g, b);
                else ((juce::PixelARGB*) bd.getPixelPointer(x, y))->setARGB(255, r, g, b);
            }
        }
    }
    frame_ = blurring::blurred(image, blur);
}

}

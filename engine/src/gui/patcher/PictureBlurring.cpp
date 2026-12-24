// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PictureBlurring.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace hum::blurring {

namespace {

constexpr int kPasses = 3;

double shareOf(PictureBlur level) {
    switch (level) {
        case PictureBlur::Soft: return 0.01;
        case PictureBlur::Medium: return 0.025;
        case PictureBlur::Strong: return 0.05;
        case PictureBlur::None: break;
    }
    return 0.0;
}

struct Bytes {
    int w = 0, h = 0, stride = 0;
    std::vector<std::uint8_t> px;

    std::uint8_t& at(int x, int y, int c) { return px[((std::size_t) y * (std::size_t) w + (std::size_t) x) * (std::size_t) stride + (std::size_t) c]; }
};

Bytes bytesOf(const juce::Image& image) {
    const juce::Image::BitmapData bd(image, juce::Image::BitmapData::readOnly);
    Bytes b{image.getWidth(), image.getHeight(), bd.pixelStride, {}};
    b.px.resize((std::size_t) b.w * (std::size_t) b.h * (std::size_t) b.stride);
    const auto row = (std::size_t) b.w * (std::size_t) b.stride;
    for (int y = 0; y < b.h; ++y) std::memcpy(b.px.data() + row * (std::size_t) y, bd.getPixelPointer(0, y), row);
    return b;
}

void writeBack(const Bytes& b, juce::Image& image) {
    juce::Image::BitmapData bd(image, juce::Image::BitmapData::writeOnly);
    const auto row = (std::size_t) b.w * (std::size_t) b.stride;
    for (int y = 0; y < b.h; ++y) std::memcpy(bd.getPixelPointer(0, y), b.px.data() + row * (std::size_t) y, row);
}

void boxPass(Bytes& b, int radius, bool across) {
    Bytes out = b;
    const int lines = across ? b.h : b.w;
    const int length = across ? b.w : b.h;
    const int span = 2 * radius + 1;
    for (int line = 0; line < lines; ++line)
        for (int c = 0; c < b.stride; ++c) {
            auto read = [&](int i) {
                i = std::clamp(i, 0, length - 1);
                return (int) (across ? b.at(i, line, c) : b.at(line, i, c));
            };
            int sum = 0;
            for (int i = -radius; i <= radius; ++i) sum += read(i);
            for (int i = 0; i < length; ++i) {
                (across ? out.at(i, line, c) : out.at(line, i, c)) = (std::uint8_t) ((sum + span / 2) / span);
                sum += read(i + radius + 1) - read(i - radius);
            }
        }
    b.px.swap(out.px);
}

}

int radiusFor(PictureBlur level, int longSide) {
    const double share = shareOf(level);
    if (share <= 0.0 || longSide <= 0) return 0;
    return std::max(1, (int) std::lround(share * longSide));
}

juce::Image blurred(const juce::Image& source, PictureBlur level) {
    if (level == PictureBlur::None || !source.isValid()) return source;
    const int longSide = std::max(source.getWidth(), source.getHeight());
    juce::Image small = source.createCopy();
    if (longSide > kSide) {
        const double k = (double) kSide / longSide;
        small = source.rescaled(std::max(1, (int) std::lround(source.getWidth() * k)),
                                std::max(1, (int) std::lround(source.getHeight() * k)),
                                juce::Graphics::mediumResamplingQuality);
    }
    const int radius = radiusFor(level, std::max(small.getWidth(), small.getHeight()));
    auto bytes = bytesOf(small);
    for (int pass = 0; pass < kPasses; ++pass) {
        boxPass(bytes, radius, true);
        boxPass(bytes, radius, false);
    }
    writeBack(bytes, small);
    return small;
}

}

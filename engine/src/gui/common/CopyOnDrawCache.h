// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <functional>
#include <utility>

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum {

class CopyOnDrawCache final : public juce::CachedComponentImage {
public:
    explicit CopyOnDrawCache(juce::Component& owner) : owner_(owner) {}

    static juce::Image copyOf(const juce::Image& source, juce::Rectangle<int> area) {
        area = area.getIntersection(source.getBounds());
        const auto type = source.getPixelData()->createType();
        juce::Image piece(source.getFormat(), std::max(1, area.getWidth()), std::max(1, area.getHeight()), false, *type);
        if (area.isEmpty()) return piece;
        const juce::Image::BitmapData from(source, area.getX(), area.getY(), area.getWidth(), area.getHeight());
        juce::Image::BitmapData to(piece, juce::Image::BitmapData::writeOnly);
        jassert(from.pixelStride == to.pixelStride);
        const auto rowBytes = (size_t) area.getWidth() * (size_t) from.pixelStride;
        for (int y = 0; y < area.getHeight(); ++y) std::memcpy(to.getLinePointer(y), from.getLinePointer(y), rowBytes);
        return piece;
    }

    void paint(juce::Graphics& g) override {
        const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
        const auto bounds = owner_.getLocalBounds();
        const auto imageBounds = bounds * scale;
        if (buffer_.isNull() || buffer_.getBounds() != imageBounds) {
            buffer_ = juce::Image(owner_.isOpaque() ? juce::Image::RGB : juce::Image::ARGB,
                                  std::max(1, imageBounds.getWidth()), std::max(1, imageBounds.getHeight()),
                                  !owner_.isOpaque());
            valid_.clear();
        }
        const auto area = g.getClipBounds().getIntersection(bounds);
        if (area.isEmpty()) return;
        if (!valid_.containsRectangle(area)) renderInvalid(area, scale);
        valid_.add(area);
        const float sx = (float) bounds.getWidth() / (float) buffer_.getWidth();
        const float sy = (float) bounds.getHeight() / (float) buffer_.getHeight();
        const auto pixels = juce::Rectangle<float>((float) area.getX() / sx, (float) area.getY() / sy,
                                                   (float) area.getWidth() / sx, (float) area.getHeight() / sy)
                                .getSmallestIntegerContainer()
                                .getIntersection(buffer_.getBounds());
        const auto piece = copyOf(buffer_, pixels);
        if (watch_) watch_(piece);
        g.setColour(juce::Colours::black.withAlpha(owner_.getAlpha()));
        g.drawImageTransformed(piece,
                               juce::AffineTransform::translation((float) pixels.getX(), (float) pixels.getY())
                                   .scaled(sx, sy),
                               false);
    }

    bool invalidateAll() override {
        valid_.clear();
        return true;
    }
    bool invalidate(const juce::Rectangle<int>& area) override {
        valid_.subtract(area);
        return true;
    }
    void releaseResources() override { buffer_ = {}; }

    void watchDrawsForTest(std::function<void(const juce::Image&)> watch) { watch_ = std::move(watch); }

private:
    void renderInvalid(juce::Rectangle<int> area, float scale) {
        const auto bounds = owner_.getLocalBounds();
        juce::RectangleList<int> invalid(area);
        invalid.subtract(valid_);
        juce::Graphics into(buffer_);
        into.addTransform(juce::AffineTransform::scale(scale));
        into.reduceClipRegion(invalid);
        if (!owner_.isOpaque()) {
            auto& lg = into.getInternalContext();
            lg.setFill(juce::Colours::transparentBlack);
            lg.fillRect(bounds, true);
            lg.setFill(juce::Colours::black);
        }
        owner_.paintEntireComponent(into, true);
    }

    juce::Component& owner_;
    juce::Image buffer_;
    juce::RectangleList<int> valid_;
    std::function<void(const juce::Image&)> watch_;
};

inline void bufferToImage(juce::Component& c, bool on) {
    if (!on) {
        c.setCachedComponentImage(nullptr);
        return;
    }
    if (dynamic_cast<CopyOnDrawCache*>(c.getCachedComponentImage()) == nullptr)
        c.setCachedComponentImage(new CopyOnDrawCache(c));
}

}

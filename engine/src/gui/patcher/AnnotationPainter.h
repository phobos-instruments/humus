// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <cstddef>
#include <map>
#include <utility>
#include <optional>
#include <string>
#include <vector>

#include <juce_graphics/juce_graphics.h>

#include "core/annotations/Annotation.h"
#include "io/SharedString.h"

namespace hum {

class AnnotationPainter {
public:
    juce::Rectangle<int> bounds(const AnnotationModel& a);
    enum class Corner { TopLeft, TopRight, BottomLeft, BottomRight };
    juce::Rectangle<int> handle(const AnnotationModel& a, float zoom, Corner corner);
    std::optional<Corner> cornerAt(const AnnotationModel& a, float zoom, juce::Point<int> p);
    static juce::Point<int> pointOf(juce::Rectangle<int> r, Corner corner);
    enum class Marks { None, Grip, Chosen };
    void paint(juce::Graphics& g, const AnnotationModel& a, Marks marks, float zoom);
    void paintFilling(juce::Graphics& g, const AnnotationModel& a, juce::Rectangle<int> area);
    void prune(const std::vector<AnnotationModel>& live, juce::uint64 stamp);
    bool showsPicture(const AnnotationModel& a);

    int picturesMadeForTest() const { return picturesMadeForTest_; }
    std::size_t levelsHeldForTest() const {
        std::size_t n = 0;
        for (const auto& [key, src] : sources_) n += src.levels.size();
        return n;
    }

    static constexpr float kGripHit = 18.0f;
    static constexpr float kGripDrawn = 9.0f;
    static void drawGrip(juce::Graphics& g, juce::Point<float> centre, float side, float stroke);

    static juce::Colour roleColour(const std::string& role);
    static juce::Colour cardFill(const std::string& role);

private:
    struct Layout {
        std::size_t sig = 0;
        juce::TextLayout text;
        int height = 0;
    };
    struct Source {
        SharedString image;
        std::vector<juce::Image> levels;
        bool tried = false;
    };
    struct Filled {
        const void* image = nullptr;
        PictureBlur blur = PictureBlur::None;
        juce::Rectangle<int> area;
        float scale = 0.0f;
        juce::Image pixels;
    };

    const Layout& layoutFor(const AnnotationModel& a);
    juce::Image pictureAt(const AnnotationModel& a, float scale);
    juce::Image pictureFor(const AnnotationModel& a, double wantW, double wantH);
    juce::Image coverOf(const AnnotationModel& a, juce::Rectangle<int> area, float scale);
    void paintNote(juce::Graphics& g, const AnnotationModel& a);
    void paintPicture(juce::Graphics& g, const AnnotationModel& a);
    void paintRefused(juce::Graphics& g, juce::Rectangle<float> r);
    void paintGrip(juce::Graphics& g, const AnnotationModel& a, float zoom);

    std::map<std::string, Layout> layouts_;
    std::map<std::pair<const void*, PictureBlur>, Source> sources_;
    std::map<std::string, Filled> filled_;
    juce::uint64 prunedAt_ = 0;
    int picturesMadeForTest_ = 0;
};

}

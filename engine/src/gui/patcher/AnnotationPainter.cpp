// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/AnnotationPainter.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <set>

#include "core/annotations/Annotations.h"
#include "core/packs/Categories.h"
#include "gui/common/Localisation.h"
#include "gui/common/NoteText.h"
#include "gui/patcher/PictureBlurring.h"
#include "gui/patcher/PictureImport.h"
#include "gui/style/Contrast.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

constexpr float kSmallestZoom = 0.05f;
constexpr float kCardRadius = 6.0f;
constexpr float kCardBlend = 0.18f;
constexpr int kMinLevelSide = 32;

std::size_t layoutSig(const AnnotationModel& a, juce::Colour colour) {
    std::size_t h = std::hash<std::string>{}(a.text);
    for (const auto v : {(std::size_t) a.w, (std::size_t) a.size, (std::size_t) a.align, (std::size_t) a.card,
                         (std::size_t) colour.getARGB()})
        h = h * 1000003u ^ v;
    return h;
}

}

juce::Colour AnnotationPainter::roleColour(const std::string& role) {
    const auto r = annotation::colourRole(role);
    if (r == "accent") return Palette::accent;
    if (r == "muted") return Palette::textDim;
    if (r == "time") return Palette::familyAccent(Family::Time);
    if (r == "motion") return Palette::familyAccent(Family::Motion);
    if (r == "sense") return Palette::familyAccent(Family::Sense);
    return Palette::text;
}

juce::Colour AnnotationPainter::cardFill(const std::string& role) {
    return Palette::panel.interpolatedWith(roleColour(role), kCardBlend);
}

const AnnotationPainter::Layout& AnnotationPainter::layoutFor(const AnnotationModel& a) {
    const auto over = a.card ? cardFill(a.colour) : Palette::background;
    const auto colour = contrast::lifted(over, roleColour(a.colour));
    const auto sig = layoutSig(a, colour);
    auto& l = layouts_[a.id];
    if (l.sig != sig || l.height == 0) {
        l.sig = sig;
        l.text = notetext::layout(a, colour);
        l.height = notetext::heightOf(a, l.text);
    }
    return l;
}

juce::Rectangle<int> AnnotationPainter::bounds(const AnnotationModel& a) {
    if (a.isPicture()) return {a.x, a.y, a.w, a.h};
    return {a.x, a.y, a.w, std::max(a.h, layoutFor(a).height)};
}

juce::Point<int> AnnotationPainter::pointOf(juce::Rectangle<int> r, Corner corner) {
    switch (corner) {
        case Corner::TopLeft: return r.getTopLeft();
        case Corner::TopRight: return r.getTopRight();
        case Corner::BottomLeft: return r.getBottomLeft();
        case Corner::BottomRight: break;
    }
    return r.getBottomRight();
}

juce::Rectangle<int> AnnotationPainter::handle(const AnnotationModel& a, float zoom, Corner corner) {
    const float z = std::max(kSmallestZoom, zoom);
    const int s = (int) std::ceil(kGripHit / z);
    const auto at = pointOf(bounds(a), corner);
    return {at.x - s / 2, at.y - s / 2, s, s};
}

std::optional<AnnotationPainter::Corner> AnnotationPainter::cornerAt(const AnnotationModel& a, float zoom, juce::Point<int> p) {
    for (const auto corner : {Corner::BottomRight, Corner::BottomLeft, Corner::TopRight, Corner::TopLeft})
        if (handle(a, zoom, corner).contains(p)) return corner;
    return std::nullopt;
}

void AnnotationPainter::paintGrip(juce::Graphics& g, const AnnotationModel& a, float zoom) {
    const float z = std::max(kSmallestZoom, zoom);
    const auto b = bounds(a);
    for (const auto corner : {Corner::TopLeft, Corner::TopRight, Corner::BottomLeft, Corner::BottomRight})
        drawGrip(g, pointOf(b, corner).toFloat(), kGripDrawn / z, 1.5f / z);
}

void AnnotationPainter::drawGrip(juce::Graphics& g, juce::Point<float> centre, float side, float stroke) {
    const auto grip = juce::Rectangle<float>(side, side).withCentre(centre);
    g.setColour(Palette::background);
    g.fillRect(grip);
    g.setColour(Palette::accent);
    g.drawRect(grip, stroke);
}

void AnnotationPainter::paint(juce::Graphics& g, const AnnotationModel& a, Marks marks, float zoom) {
    if (a.isPicture()) paintPicture(g, a);
    else paintNote(g, a);
    if (marks == Marks::Grip && !a.locked) paintGrip(g, a, zoom);
    if (marks != Marks::Chosen) return;
    const auto b = bounds(a).toFloat().expanded(3.0f);
    g.setColour(Palette::accent);
    if (a.locked) {
        juce::Path outline;
        outline.addRoundedRectangle(b, 4.0f);
        const float dashes[] = {4.0f, 3.0f};
        juce::Path dashed;
        juce::PathStrokeType(1.5f).createDashedStroke(dashed, outline, dashes, 2);
        g.fillPath(dashed);
        return;
    }
    g.drawRoundedRectangle(b, 4.0f, 1.5f);
    paintGrip(g, a, zoom);
}

void AnnotationPainter::paintNote(juce::Graphics& g, const AnnotationModel& a) {
    const auto& l = layoutFor(a);
    const auto b = bounds(a).toFloat();
    if (a.card) {
        g.setColour(cardFill(a.colour));
        g.fillRoundedRectangle(b, kCardRadius);
        g.setColour(roleColour(a.colour).withAlpha(alpha::muted));
        g.drawRoundedRectangle(b.reduced(0.5f), kCardRadius, 1.0f);
    }
    const auto pad = (float) notetext::padding(a.card);
    l.text.draw(g, b.reduced(pad));
}

juce::Image AnnotationPainter::pictureAt(const AnnotationModel& a, float scale) {
    return pictureFor(a, (double) a.w * scale, (double) a.h * scale);
}

juce::Image AnnotationPainter::pictureFor(const AnnotationModel& a, double wantW, double wantH) {
    auto& src = sources_[{a.imageBase64.identity(), a.blur}];
    if (!src.tried) {
        src.tried = true;
        src.image = a.imageBase64;
        auto full = blurring::blurred(pictures::decodeStored(src.image.str()), a.blur);
        ++picturesMadeForTest_;
        if (full.isValid()) src.levels.push_back(std::move(full));
    }
    if (src.levels.empty()) return {};
    std::size_t level = 0;
    for (;;) {
        const auto& cur = src.levels[level];
        const int halfW = cur.getWidth() / 2;
        const int halfH = cur.getHeight() / 2;
        if (halfW < kMinLevelSide || halfH < kMinLevelSide || halfW < wantW || halfH < wantH) break;
        if (level + 1 == src.levels.size()) {
            src.levels.push_back(cur.rescaled(halfW, halfH, juce::Graphics::highResamplingQuality));
            ++picturesMadeForTest_;
        }
        ++level;
    }
    return src.levels[level];
}

juce::Image AnnotationPainter::coverOf(const AnnotationModel& a, juce::Rectangle<int> area, float scale) {
    const auto natural = pictureFor(a, std::numeric_limits<double>::max(), std::numeric_limits<double>::max());
    if (!natural.isValid() || area.isEmpty()) return {};
    const int outW = std::max(1, juce::roundToInt((float) area.getWidth() * scale));
    const int outH = std::max(1, juce::roundToInt((float) area.getHeight() * scale));
    const double k = std::max((double) outW / natural.getWidth(), (double) outH / natural.getHeight());
    const double drawW = natural.getWidth() * k;
    const double drawH = natural.getHeight() * k;
    juce::Image out(juce::Image::ARGB, outW, outH, true);
    juce::Graphics into(out);
    into.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    into.drawImage(pictureFor(a, drawW, drawH),
                   juce::Rectangle<double>((outW - drawW) / 2.0, (outH - drawH) / 2.0, drawW, drawH).toFloat());
    ++picturesMadeForTest_;
    return out;
}

void AnnotationPainter::paintFilling(juce::Graphics& g, const AnnotationModel& a, juce::Rectangle<int> area) {
    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    auto& f = filled_[a.id];
    if (f.image != a.imageBase64.identity() || f.blur != a.blur || f.area != area || f.scale != scale)
        f = {a.imageBase64.identity(), a.blur, area, scale, coverOf(a, area, scale)};
    if (!f.pixels.isValid()) {
        paintRefused(g, area.toFloat());
        return;
    }
    g.saveState();
    g.setOpacity((float) a.opacity);
    g.drawImage(f.pixels, area.toFloat());
    g.restoreState();
}

bool AnnotationPainter::showsPicture(const AnnotationModel& a) {
    return a.isPicture() && pictureAt(a, 1.0f).isValid();
}

void AnnotationPainter::paintPicture(juce::Graphics& g, const AnnotationModel& a) {
    const auto b = bounds(a).toFloat();
    const auto img = pictureAt(a, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (!img.isValid()) {
        paintRefused(g, b);
        return;
    }
    g.saveState();
    g.setOpacity((float) a.opacity);
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    g.drawImage(img, b);
    g.restoreState();
}

void AnnotationPainter::paintRefused(juce::Graphics& g, juce::Rectangle<float> r) {
    juce::Path frame;
    frame.addRectangle(r.reduced(0.5f));
    const float dashes[] = {6.0f, 4.0f};
    juce::Path dashed;
    juce::PathStrokeType(1.0f).createDashedStroke(dashed, frame, dashes, 2);
    g.setColour(Palette::textDim);
    g.fillPath(dashed);
    g.setFont(13.0f);
    g.drawFittedText(tr("canvas-pictures.cant-show", "Can't show this picture"), r.reduced(6.0f).toNearestInt(),
                     juce::Justification::centred, 3);
}

void AnnotationPainter::prune(const std::vector<AnnotationModel>& live, juce::uint64 stamp) {
    if (stamp == prunedAt_) return;
    prunedAt_ = stamp;
    std::set<std::string> ids, filling;
    std::set<std::pair<const void*, PictureBlur>> pictures;
    for (const auto& a : live) {
        ids.insert(a.id);
        if (a.isPicture()) pictures.insert({a.imageBase64.identity(), a.blur});
        if (a.fillsWindow()) filling.insert(a.id);
    }
    for (auto it = layouts_.begin(); it != layouts_.end();)
        it = ids.count(it->first) != 0 ? std::next(it) : layouts_.erase(it);
    for (auto it = sources_.begin(); it != sources_.end();)
        it = pictures.count(it->first) != 0 ? std::next(it) : sources_.erase(it);
    for (auto it = filled_.begin(); it != filled_.end();)
        it = filling.count(it->first) != 0 ? std::next(it) : filled_.erase(it);
}

}

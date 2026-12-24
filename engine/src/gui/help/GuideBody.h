// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cmath>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/app/AppPaths.h"
#include "gui/help/HelpMarkdown.h"
#include "gui/help/SelectableText.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

struct TextRhythm {
    float item = 3.0f, block = 12.0f, section = 12.0f;
};

class GuideBody : public SelectableText {
public:
    explicit GuideBody(const juce::String& raw, help_detail::Dialect dialect = help_detail::Dialect::Help, TextRhythm rhythm = {})
        : rhythm_(rhythm) {
        const auto blocks = help_detail::parseMarkdown(raw, false, dialect);
        const juce::Font fBody(juce::FontOptions(14.5f));
        const juce::Font fName(juce::FontOptions(14.5f).withStyle("Bold"));
        const juce::Font fMono(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 13.0f, juce::Font::plain));
        const juce::Font fH[3] = {juce::Font(juce::FontOptions(19.0f).withStyle("Bold")),
                                  juce::Font(juce::FontOptions(15.5f).withStyle("Bold")),
                                  juce::Font(juce::FontOptions(14.5f).withStyle("Bold"))};
        using K = help_detail::Block;
        for (size_t i = 0; i < blocks.size(); ++i) {
            const auto& blk = blocks[i];
            Chunk c;
            if (blk.kind == K::Image) {
                c.img = juce::ImageFileFormat::loadFrom(resolveAssetRef(blk.a));
                if (c.img.isNull()) continue;
            } else if (blk.kind == K::Header) {
                c.section = true;
                const auto& f = fH[juce::jlimit(1, 3, blk.level) - 1];
                help_detail::appendRich(c.attr, blk.a, blk.rich, f, f, Palette::accent);
            } else if (blk.kind == K::Code) {
                c.code = true;
                c.attr.append(blk.a, fMono, Palette::text);
            } else if (blk.kind == K::Def) {
                c.attr.append(blk.a, fName, Palette::text);
                help_detail::appendRich(c.attr, "  " + blk.b, blk.rich, fBody, fName, Palette::text, fMono, Palette::text, &c.links,
                                        Palette::accent);
                c.tight = i > 0 && blocks[i - 1].kind == K::Def;
            } else {
                const auto dim = blk.level < 0;
                help_detail::appendRich(c.attr, blk.bullet ? markOf(blk) + blk.a : blk.a, blk.rich, fBody, fName,
                                        dim ? Palette::textDim : Palette::text, fMono, Palette::text, &c.links, Palette::accent);
                c.tight = blk.bullet && i > 0 && blocks[i - 1].bullet;
            }
            chunks_.push_back(std::move(c));
        }
    }

    void layoutTo(int width, int minHeight) {
        colW_ = (float) juce::jmin(width - 24, 560);
        float y = 0.0f;
        for (auto& c : chunks_) {
            if (y > 0.0f) y += gapBefore(c);
            c.y = y;
            if (c.img.isValid()) {
                const float w = juce::jmin(colW_, (float) c.img.getWidth());
                c.imgH = w * (float) c.img.getHeight() / (float) c.img.getWidth();
                y += c.imgH;
                continue;
            }
            c.layout = juce::TextLayout();
            c.layout.createLayout(c.attr, colW_ - 2.0f * inset(c));
            y += c.layout.getHeight() + 2.0f * inset(c);
        }
        textH_ = (float) std::ceil(y);
        setSize(width, juce::jmax((int) textH_ + 16, minHeight));
        for (auto& c : chunks_) c.linkAreas = help_detail::linkAreasOf(c.layout, c.links, textOrigin(c));
    }
    float textHeight() const { return textH_; }

    help_detail::LinkAreas linkAreasForTest() const {
        help_detail::LinkAreas out;
        for (const auto& c : chunks_) out.insert(out.end(), c.linkAreas.begin(), c.linkAreas.end());
        return out;
    }
    int codeBlocksForTest() const {
        int n = 0;
        for (const auto& c : chunks_) n += c.code ? 1 : 0;
        return n;
    }

    void paint(juce::Graphics& g) override {
        paintSelection(g);
        for (auto& c : chunks_) {
            if (c.img.isValid()) {
                const float w = juce::jmin(colW_, (float) c.img.getWidth());
                g.drawImage(c.img, juce::Rectangle<float>(left() + (colW_ - w) * 0.5f, top() + c.y, w, c.imgH),
                            juce::RectanglePlacement::centred);
                continue;
            }
            if (c.code) {
                g.setColour(Palette::panel);
                g.fillRoundedRectangle({left(), top() + c.y, colW_, c.layout.getHeight() + 2.0f * kCodeInset}, kCodeCorner);
            }
            const auto at = textOrigin(c);
            c.layout.draw(g, {at.x, at.y, colW_ - 2.0f * inset(c), c.layout.getHeight()});
        }
    }

    void mouseMove(const juce::MouseEvent& e) override {
        setMouseCursor(urlAt(e.position).isNotEmpty() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::IBeamCursor);
    }

    void mouseUp(const juce::MouseEvent& e) override {
        if (draggedToSelect() || e.mods.isPopupMenu()) return;
        if (const auto url = urlAt(e.position); url.isNotEmpty()) juce::URL(url).launchInDefaultBrowser();
    }

protected:
    std::vector<TextSpan> textSpans() const override {
        std::vector<TextSpan> out;
        for (const auto& c : chunks_) {
            if (c.img.isValid()) continue;
            const auto at = textOrigin(c);
            out.push_back({&c.layout, at, c.attr.getText(), {}, {left(), top() + c.y, colW_, c.layout.getHeight() + 2.0f * inset(c)}});
        }
        return out;
    }

private:
    static constexpr float kCodeInset = 8.0f;
    static constexpr float kCodeCorner = 4.0f;

    struct Chunk {
        juce::AttributedString attr;
        juce::TextLayout layout;
        juce::Image img;
        std::vector<help_detail::TextLink> links;
        help_detail::LinkAreas linkAreas;
        float y = 0.0f, imgH = 0.0f;
        bool tight = false;
        bool section = false;
        bool code = false;
    };

    float gapBefore(const Chunk& c) const { return c.tight ? rhythm_.item : c.section ? rhythm_.section : rhythm_.block; }
    static float inset(const Chunk& c) { return c.code ? kCodeInset : 0.0f; }
    static juce::String markOf(const help_detail::Block& b) {
        return (b.mark.isNotEmpty() ? b.mark : juce::String::fromUTF8("\xe2\x80\xa2")) + "  ";
    }
    float left() const { return ((float) getWidth() - colW_) * 0.5f; }
    float top() const { return ((float) getHeight() - textH_) * 0.5f; }
    juce::Point<float> textOrigin(const Chunk& c) const { return {left() + inset(c), top() + c.y + inset(c)}; }

    juce::String urlAt(juce::Point<float> p) const {
        for (const auto& c : chunks_)
            if (const auto url = help_detail::urlIn(c.linkAreas, p); url.isNotEmpty()) return url;
        return {};
    }

    TextRhythm rhythm_;
    std::vector<Chunk> chunks_;
    float colW_ = 560.0f, textH_ = 0.0f;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <optional>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/editor/MomentaryPress.h"
#include "gui/style/Colours.h"
#include "gui/style/IconGlyph.h"
#include "gui/style/LitPad.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

class MomentaryButton : public juce::TextButton, private juce::Timer {
public:
    MomentaryButton(std::string param, const juce::String& caption, bool holdable = false,
                    bool confirmHold = false)
        : juce::TextButton(caption), param_(std::move(param)), press_(holdable, confirmHold) {
        setColour(juce::TextButton::buttonColourId, Palette::panelLight);
        setColour(juce::TextButton::buttonOnColourId, Palette::accent);
        setColour(juce::TextButton::textColourOffId, Palette::text);
        setColour(juce::TextButton::textColourOnId, Palette::background);
        setTriggeredOnMouseDown(true);
        if (press_.firesOnClick()) onClick = [this] {
            press_.click();
            syncTimer();
        };
    }
    ~MomentaryButton() override { stopTimer(); }

    static constexpr float kIconScale = 0.5f;

    void setIcon(IconGlyph glyph) {
        icon_ = glyph;
        setTooltip(getButtonText());
        repaint();
    }
    std::optional<IconGlyph> icon() const { return icon_; }
    void wearLitPad(int family, bool primary = false) {
        litPad_ = true;
        litFamily_ = family;
        primary_ = primary;
        repaint();
    }

    bool confirmHold() const { return press_.confirmHold(); }

    static constexpr float kDimAlpha = 0.35f;
    static constexpr float kPrimaryCorner = 6.0f, kPrimaryFont = 18.0f, kPrimaryIcon = 0.62f;
    const std::string& param() const { return param_; }

    void setWriter(std::function<void(double)> write, std::function<int()> coverTicks) {
        press_.write = std::move(write);
        press_.coverTicks = std::move(coverTicks);
    }

    void showLamp(bool on, juce::Colour tint, bool dim) {
        if (findColour(buttonOnColourId) != tint) setColour(buttonOnColourId, tint);
        if (getToggleState() != on) setToggleState(on, juce::dontSendNotification);
        if (isEnabled() == dim) {
            setEnabled(!dim);
            setAlpha(dim ? kDimAlpha : 1.0f);
        }
    }

    void showLocked(bool locked) {
        if (locks_ && locked_ == locked) return;
        locks_ = true;
        locked_ = locked;
        repaint();
    }

    void paintPrimary(juce::Graphics& g, bool over, bool held) {
        const auto accent = litFamily_ >= 0 ? Palette::familyAccent((Family) litFamily_) : Palette::accent;
        const auto lit = LitPad::lamp(accent);
        const auto r = getLocalBounds().toFloat().reduced(1.0f).translated(0.0f, held ? 1.0f : 0.0f);
        const auto face = held ? lit.brighter(0.15f) : (over ? lit.brighter(0.06f) : lit);
        g.setGradientFill(juce::ColourGradient(face.brighter(0.3f), r.getX(), r.getY(), face.darker(0.1f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, kPrimaryCorner);
        g.setColour(ink::lit::shadow.withAlpha(alpha::dim));
        g.drawRoundedRectangle(r, kPrimaryCorner, 1.0f);
        const auto ink = LitPad::inkOn(lit, lit);
        g.setColour(ink);
        if (icon_) {
            const float side = juce::jmin(r.getWidth(), r.getHeight()) * kPrimaryIcon;
            drawIconGlyph(g, *icon_, r.withSizeKeepingCentre(side, side), ink, isEnabled());
            return;
        }
        g.setFont(juce::FontOptions(juce::jmin(kPrimaryFont, r.getHeight() * 0.45f), juce::Font::bold));
        g.drawFittedText(getButtonText(), r.toNearestInt().reduced(4, 0), juce::Justification::centred, 1, 0.8f);
    }

    void paintButton(juce::Graphics& g, bool over, bool down) override {
        const bool held = getToggleState() || down;
        if (litPad_ && primary_) {
            paintPrimary(g, over, held);
            return;
        }
        if (litPad_) {
            const auto accent = litFamily_ >= 0 ? Palette::familyAccent((Family) litFamily_) : Palette::accent;
            LitPad::paintCap(g, getLocalBounds().toFloat(), LitPad::Look{icon_, icon_ ? juce::String() : getButtonText()},
                             locks_ ? locked_ : held, over, down, LitPad::lamp(accent), LitPad::unlit(accent),
                             locks_ && held && !locked_);
            paintConfirm(g);
            return;
        }
        if (!icon_) {
            juce::TextButton::paintButton(g, over, down);
            paintConfirm(g);
            return;
        }
        const bool on = getToggleState();
        getLookAndFeel().drawButtonBackground(g, *this, findColour(on ? buttonOnColourId : buttonColourId),
                                              over, down);
        const float side = juce::jmin((float) getWidth(), (float) getHeight()) * kIconScale;
        const auto fg = findColour(on ? textColourOnId : textColourOffId);
        g.setColour(fg);
        drawIconGlyph(g, *icon_, getLocalBounds().toFloat().withSizeKeepingCentre(side, side),
                      fg, isEnabled(), on);
        paintConfirm(g);
    }

    void mouseDown(const juce::MouseEvent& e) override {
        juce::TextButton::mouseDown(e);
        press_.down(e.mods.isPopupMenu());
        syncTimer();
    }
    void mouseUp(const juce::MouseEvent& e) override {
        juce::TextButton::mouseUp(e);
        const bool wasConfirming = press_.confirming();
        press_.up(e.mods.isPopupMenu());
        syncTimer();
        if (wasConfirming) repaint();
    }

protected:
    void paintConfirm(juce::Graphics& g) const {
        if (!press_.confirming()) return;
        const auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(Palette::accent.withAlpha(alpha::muted));
        g.fillRoundedRectangle(r.withWidth(r.getWidth() * (float) press_.confirmFraction()), 4.0f);
    }

private:
    bool litPad_ = false;
    bool primary_ = false;
    bool locks_ = false, locked_ = false;
    int litFamily_ = -1;
    void syncTimer() {
        if (press_.takeRestart()) startTimerHz(momentary::kTicksPerSecond);
        else if (!press_.running()) stopTimer();
    }

    void timerCallback() override {
        const bool wasConfirming = press_.confirming();
        press_.tick();
        syncTimer();
        if (wasConfirming) repaint();
    }

    std::string param_;
    momentary::Press press_;
    std::optional<IconGlyph> icon_;
};

}

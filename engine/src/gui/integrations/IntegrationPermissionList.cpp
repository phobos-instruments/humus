// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationPermissionList.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "gui/common/Localisation.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr int kMarkW = 26;
constexpr int kRowPad = 4;
constexpr float kTickSide = 16.0f;
constexpr float kDotSide = 5.0f;
constexpr float kReach = 3.0f;
constexpr int kColumns = 2;
constexpr int kColumnGap = 20;
constexpr float kTextFont = 12.0f;

}

class IntegrationPermissionList::Row : public juce::ToggleButton {
public:
    Row(const PermissionAsked& asked, bool choosable) : name(asked.name), choosable_(choosable), asked_(asked) {
        setButtonText(asked.title + ": " + asked.words);
        setToggleState(asked.allowed, juce::dontSendNotification);
        setInterceptsMouseClicks(choosable, false);
        setWantsKeyboardFocus(choosable);
        setMouseClickGrabsKeyboardFocus(false);
    }

    int layoutTo(int width) {
        const juce::Font plain{juce::FontOptions(kTextFont)};
        const juce::Font bold{juce::FontOptions(kTextFont).withStyle("Bold")};
        juce::AttributedString text;
        text.setWordWrap(juce::AttributedString::byWord);
        text.append(asked_.title + ": ", bold, Palette::text);
        text.append(asked_.words, plain, Palette::text);
        if (asked_.isNew)
            text.append("\n" + tr("integrations.permission-new", "New in this version, so it starts switched off."), plain, Palette::warnAmber());
        layout_.createLayout(text, (float) (width - kMarkW));
        setSize(width, std::max((int) kTickSide, (int) std::ceil(layout_.getHeight())) + 2 * kRowPad);
        const float lineH = layout_.getNumLines() > 0 ? layout_.getLine(0).getLineBounds().getHeight() : kTickSide;
        tick_ = {0.0f, (float) kRowPad + (lineH - kTickSide) * 0.5f, kTickSide, kTickSide};
        return getHeight();
    }

    juce::Rectangle<float> tickArea() const { return tick_; }
    bool hitTest(int x, int y) override { return tick_.expanded(kReach).contains((float) x, (float) y); }

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override {
        if (choosable_) {
            getLookAndFeel().drawTickBox(g, *this, tick_.getX(), tick_.getY(), kTickSide, kTickSide, getToggleState(), isEnabled(),
                                         highlighted, down);
        } else {
            g.setColour(Palette::textDim);
            g.fillEllipse(tick_.withSizeKeepingCentre(kDotSide, kDotSide));
        }
        if (hasKeyboardFocus(true)) {
            g.setColour(Palette::accent);
            g.drawRect(tick_.expanded(1.0f), 1.0f);
        }
        layout_.draw(g, {(float) kMarkW, (float) kRowPad, (float) (getWidth() - kMarkW), (float) (getHeight() - 2 * kRowPad)});
    }

    const std::string name;

private:
    bool choosable_;
    PermissionAsked asked_;
    juce::TextLayout layout_;
    juce::Rectangle<float> tick_;
};

IntegrationPermissionList::IntegrationPermissionList(const std::vector<PermissionAsked>& asked, bool choosable) {
    for (const auto& a : asked) {
        auto row = std::make_unique<Row>(a, choosable);
        row->onClick = [this, r = row.get()] {
            if (onChoice) onChoice(r->name, r->getToggleState());
        };
        addAndMakeVisible(*row);
        rows_.push_back(std::move(row));
    }
}

IntegrationPermissionList::~IntegrationPermissionList() = default;

int IntegrationPermissionList::layoutTo(int width) {
    const int columnW = (width - (kColumns - 1) * kColumnGap) / kColumns;
    int y = 0, lineH = 0, column = 0;
    for (auto& row : rows_) {
        if (column == kColumns) {
            y += lineH;
            lineH = column = 0;
        }
        row->setTopLeftPosition(column * (columnW + kColumnGap), y);
        lineH = std::max(lineH, row->layoutTo(columnW));
        ++column;
    }
    y += lineH;
    setSize(width, y);
    return y;
}

juce::Point<int> IntegrationPermissionList::tickForTest(const std::string& permission) const {
    for (const auto& row : rows_)
        if (row->name == permission) return row->getPosition() + row->tickArea().getCentre().roundToInt();
    return {-1, -1};
}

juce::Button* IntegrationPermissionList::rowForTest(const std::string& permission) const {
    for (const auto& row : rows_)
        if (row->name == permission) return row.get();
    return nullptr;
}

}

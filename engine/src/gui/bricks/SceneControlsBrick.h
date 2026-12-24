// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/bricks/PolledBrick.h"
#include "gui/common/Localisation.h"
#include "gui/editor/LayoutEditor.h"
#include "gui/editor/video/SceneControlsPanel.h"
#include "gui/host/EditorHost.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"
#include "gui/video/SceneControlsAdopt.h"
#include "gui/video/SceneControlsOf.h"
#include "gui/video/VideoDeckPool.h"

namespace hum {

class SceneControlsBrick : public PolledBrick {
public:
    static constexpr int kEvery = 8;

    SceneControlsBrick(EditorHost& host, std::string organism, std::string sceneParam, int designWidth)
        : PolledBrick(host, organism, kEvery), editors_(host), sceneParam_(std::move(sceneParam)),
          designW_(std::max(1, designWidth)) {
        empty_.setText(tr("scene-controls.none", "This scene has no controls of its own"), juce::dontSendNotification);
        empty_.setJustificationType(juce::Justification::centred);
        empty_.setColour(juce::Label::textColourId, Palette::textDim);
        addChildComponent(empty_);
        refresh();
    }

    void reloadValues() override {
        refresh();
        if (face_ != nullptr) face_->reloadValues();
    }
    void refreshAutomatedValues() override {
        if (face_ != nullptr) face_->refreshAutomatedValues();
    }
    void reloadTextValues() override { refresh(); }
    int preferredContentWidth() const override { return designW_; }
    int preferredContentHeight(int) const override { return scenepanel::kSectionH; }

    void resized() override {
        if (face_ != nullptr) face_->setBounds(faceArea());
        empty_.setBounds(getLocalBounds());
    }

    void paint(juce::Graphics& g) override {
        if (pages_.size() < 2) return;
        const auto r = pagerArea().toFloat();
        const float third = r.getHeight() / 3.0f;
        const auto arrow = [&g](juce::Rectangle<float> box, bool back, bool live) {
            const auto c = box.getCentre();
            const float s = std::min(box.getWidth(), box.getHeight()) * 0.22f;
            juce::Path p;
            p.addTriangle(c.x + (back ? s : -s), c.y - s, c.x + (back ? s : -s), c.y + s, c.x + (back ? -s : s), c.y);
            g.setColour(Palette::text.withAlpha(live ? 1.0f : alpha::dim));
            g.fillPath(p);
        };
        arrow(r.withHeight(third), true, page_ > 0);
        arrow(r.withTrimmedTop(2.0f * third), false, page_ + 1 < (int) pages_.size());
        g.setColour(Palette::textDim);
        g.setFont(juce::FontOptions(10.0f * scale()));
        g.drawText(juce::String(page_ + 1) + "/" + juce::String((int) pages_.size()),
                   r.withTrimmedTop(third).withHeight(third), juce::Justification::centred, false);
    }

    void mouseUp(const juce::MouseEvent& e) override {
        const auto r = pagerArea();
        if (pages_.size() < 2 || !r.contains(e.getPosition())) return;
        turn(e.y < r.getCentreY() ? -1 : 1);
    }

    int pageForTest() const { return page_; }
    int pageCountForTest() const { return (int) pages_.size(); }
    void turnForTest(int by) { turn(by); }
    const std::vector<scenecontrols::Control>& controlsForTest() const { return controls_; }

protected:
    void poll() override { refresh(); }

private:
    float scale() const { return (float) getWidth() / (float) designW_; }
    int faceWidth() const { return designW_ - (pages_.size() > 1 ? scenepanel::kPagerW : 0); }
    juce::Rectangle<int> faceArea() const {
        return getLocalBounds().withWidth(juce::roundToInt((float) faceWidth() * scale()));
    }
    juce::Rectangle<int> pagerArea() const { return getLocalBounds().withTrimmedLeft(faceArea().getWidth()); }

    std::string sceneText() const {
        if (const auto* cm = host_.model().byName(name_))
            for (const auto& p : cm->properties)
                if (p.name == sceneParam_) return p.text;
        return {};
    }

    void refresh() {
        const auto scene = sceneText();
        const auto file = VideoDeckPool::resolveTape(host_.documentPath(), juce::String(scene));
        const auto stamp = sceneModified(file);
        if (described_ && scene == scene_ && stamp == stamp_) return;
        described_ = true;
        if (scene != scene_) page_ = 0;
        scene_ = scene;
        stamp_ = stamp;
        controls_ = controlsOfScene(juce::String(scene), file).controls;
        keepSavedSlots(host_, name_, scene, controls_);
        adoptSceneControls(host_, name_, controls_, sceneSourceOf(host_, name_, scene), scene);
        pages_ = scenepanel::pagesOf(controls_, tr("scene-controls.controls", "Controls").toStdString(), designW_);
        showPage(std::min(page_, std::max(0, (int) pages_.size() - 1)));
    }

    void turn(int by) {
        const int next = std::clamp(page_ + by, 0, std::max(0, (int) pages_.size() - 1));
        if (next != page_) showPage(next);
    }

    void showPage(int index) {
        page_ = index;
        face_.reset();
        empty_.setVisible(pages_.empty());
        if (!pages_.empty()) {
            face_ = std::make_unique<LayoutEditor>(
                editors_, name_, scenepanel::specFor(controls_, pages_[(std::size_t) index], faceWidth()));
            face_->setWearsCollar(false);
            addAndMakeVisible(*face_);
        }
        resized();
        repaint();
    }

    EditorHost& editors_;
    std::string sceneParam_;
    int designW_;
    std::string scene_;
    juce::Time stamp_;
    bool described_ = false;
    std::vector<scenecontrols::Control> controls_;
    std::vector<scenepanel::Page> pages_;
    int page_ = 0;
    std::unique_ptr<LayoutEditor> face_;
    juce::Label empty_;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "core/params/ParamSchema.h"
#include "gui/host/VideoHost.h"
#include "gui/common/UiTicker.h"
#include "gui/video/VideoPreviewStore.h"
#include "gui/video/VideoTakeSink.h"
#include "gui/video/VisualGlCanvas.h"
#include "gui/video/VisualPlanBuilder.h"
#include "hum/caps/Video.h"

namespace hum {

class VideoRenderService {
public:
    static constexpr int kBrickW = 320, kBrickH = 180;

    explicit VideoRenderService(VideoHost& host) : host_(host), builder_(host) {
        tickerId_ = UiTicker::instance().add([this] { tick(); });
    }

    ~VideoRenderService() {
        UiTicker::instance().remove(tickerId_);
        stage_.reset();
    }

    void setSuppressed(std::function<bool(const std::string&)> fn) {
        suppressed_ = std::move(fn);
    }

    void want(const std::string& node, int w, int h, bool on) {
        auto& e = extra_[node];
        e.count += on ? 1 : -1;
        e.w = std::max(e.w, w);
        e.h = std::max(e.h, h);
        if (e.count <= 0) extra_.erase(node);
    }

    static bool previewSwitchedOff(ModelHost& host, const std::string& node) {
        const auto* cm = host.model().byName(node);
        if (cm == nullptr) return false;
        for (const auto& d : schemaFor(cm->classRaw))
            if (d.name == "Preview") return host.liveParamValue(node, d.name) < 0.5;
        return false;
    }

    static bool previewable(VideoHost& host, const std::string& node, bool evenSwitchedOff = false) {
        auto* c = host.liveOrganism(node);
        if (c == nullptr || (!evenSwitchedOff && previewSwitchedOff(host, node))) return false;
        return isVideoOutputNode(host, node) || dynamic_cast<VideoNode*>(c) != nullptr;
    }

    void tick() {
        std::vector<VisualPlanBuilder::Want> wants;
        const auto scope = host_.videoScope();
        for (const auto& key : VideoPreviewStore::instance().wantedNodes()) {
            if (key.rfind(scope, 0) != 0) continue;
            const auto n = key.substr(scope.size());
            if (suppressed_ && suppressed_(n)) continue;
            const int width = VideoPreviewStore::instance().wantedWidth(key);
            if (!previewable(host_, n, width > 0)) continue;
            const auto shape = VideoPreviewStore::widened(previewShape(n), width);
            wants.push_back({n, isVideoOutputNode(host_, n), shape.first, shape.second, true});
        }
        for (const auto& [node, e] : extra_)
            wants.push_back({node, true, e.w, e.h, false});
        for (const auto& e : VideoTakeStore::instance().entries())
            if (e.node.rfind(scope, 0) == 0)
                wants.push_back({e.node.substr(scope.size()), true, e.w, e.h, false, e.sink});
        lastTapCount_ = (int) wants.size();
        if (wants.empty()) {
            stage_.reset();
            return;
        }
        int w = 2, h = 2;
        for (const auto& want : wants) {
            w = std::max(w, want.w);
            h = std::max(h, want.h);
        }
        if (stage_ == nullptr || stage_->canvas.getWidth() != w
            || stage_->canvas.getHeight() != h)
            stage_ = std::make_unique<Stage>(w, h);
        stage_->canvas.setStoreScope(scope);
        last_ = builder_.buildAll(wants);
        noteSourceShapes();
        stage_->canvas.setPlan(last_);
        stage_->canvas.pump();
    }

    const visual::Plan& lastPlanForTest() const { return last_; }
    int lastTapCount() const { return lastTapCount_; }
    bool stageLit() const { return stage_ != nullptr; }

private:
    struct Stage : juce::Component {
        GlCanvas canvas;

        Stage(int w, int h) {
            setOpaque(true);
            canvas.setBounds(0, 0, w, h);
            addAndMakeVisible(canvas);
            const auto* display =
                juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
            const auto area = display != nullptr
                                  ? display->totalArea
                                  : juce::Rectangle<int>(0, 0, 800, 600);
            setBounds(area.getRight() - 2, area.getBottom() - 2, 2, 2);
            addToDesktop(juce::ComponentPeer::windowIsTemporary
                         | juce::ComponentPeer::windowIgnoresMouseClicks);
            setVisible(true);
            canvas.setPaused(true);
        }

        ~Stage() override { removeFromDesktop(); }

        void paint(juce::Graphics&) override {}
    };

    static constexpr int kShapeMinH = 120, kShapeMaxH = 480, kShapeSlack = 8;

    std::pair<int, int> previewShape(const std::string& node) const {
        const auto it = shapes_.find(node);
        if (it == shapes_.end() || it->second.first <= 0 || it->second.second <= 0)
            return {kBrickW, kBrickH};
        const double aspect = (double) it->second.first / (double) it->second.second;
        if (!(aspect > 0.1) || !(aspect < 10.0)) return {kBrickW, kBrickH};
        const int h = std::clamp((int) std::lround(kBrickW / aspect), kShapeMinH, kShapeMaxH);
        return {kBrickW, h};
    }

    void noteSourceShapes() {
        for (const auto& tap : last_.taps) {
            if (tap.sink != nullptr || tap.step < 0 || tap.step >= (int) last_.steps.size()) continue;
            const auto& frame = last_.steps[(std::size_t) tap.step].frame;
            if (frame == nullptr || frame->width <= 0 || frame->height <= 0) continue;
            auto& held = shapes_[tap.node];
            const bool settled = held.first > 0
                                 && std::abs(held.first * frame->height - held.second * frame->width)
                                        <= kShapeSlack * held.second;
            if (!settled) held = {frame->width, frame->height};
        }
    }

    struct Extra {
        int count = 0, w = 0, h = 0;
    };

    VideoHost& host_;
    VisualPlanBuilder builder_;
    std::unique_ptr<Stage> stage_;
    visual::Plan last_;
    std::map<std::string, Extra> extra_;
    std::map<std::string, std::pair<int, int>> shapes_;
    std::function<bool(const std::string&)> suppressed_;
    int tickerId_ = 0, lastTapCount_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VideoRenderService)
};

}

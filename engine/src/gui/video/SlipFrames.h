// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cstddef>
#include <deque>
#include <memory>
#include <vector>

#include "gui/video/VideoLayer.h"

namespace hum {

class SlipFrames {
public:
    using Frame = VideoLayer::Frame;
    static constexpr double kLeadSeconds = 0.6, kRollSeconds = 2.5, kReach = 0.25;
    static constexpr std::size_t kMostBytes = 320u * 1024u * 1024u;

    void remember(const std::shared_ptr<const Frame>& f, bool rolling, double heard) {
        if (!rolling) highest_ = -1.0;
        else highest_ = std::max(highest_, heard);
        if (f == nullptr || f->pts < 0.0) return;
        if (!frames_.empty() && f.get() == frames_.back().get()) return;
        if (rolling && f->pts > highest_ + kReach) return;
        if (!frames_.empty() && f->pts < frames_.back()->pts - 1.0e-6) {
            if (rolling) return;
            clear();
        }
        frames_.push_back(f);
        bytes_ += bytesOf(*f);
        const double keep = rolling ? kRollSeconds : kLeadSeconds;
        while (frames_.size() > 1
               && (frames_.back()->pts - frames_.front()->pts > keep || bytes_ > kMostBytes)) {
            bytes_ -= bytesOf(*frames_.front());
            frames_.pop_front();
        }
    }

    std::shared_ptr<const Frame> at(double seconds) const {
        if (frames_.empty()) return nullptr;
        std::vector<double> times;
        times.reserve(frames_.size());
        for (const auto& f : frames_) times.push_back(f->pts);
        const int i = heldFrameFor(times, seconds, kReach);
        if (i >= 0) return frames_[(std::size_t) i];
        return seconds < frames_.front()->pts ? frames_.front() : nullptr;
    }

    void clear() {
        frames_.clear();
        bytes_ = 0;
    }

    std::size_t size() const { return frames_.size(); }
    std::size_t bytes() const { return bytes_; }

private:
    static std::size_t bytesOf(const Frame& f) {
        const std::size_t surface = f.native != nullptr ? (std::size_t) f.width * (std::size_t) f.height * 4u : 0u;
        return f.bgra.size() + f.blocks.size() + surface;
    }

    std::deque<std::shared_ptr<const Frame>> frames_;
    std::size_t bytes_ = 0;
    double highest_ = -1.0;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <deque>
#include <optional>
#include <utility>

#include "gui/video/VisualPlan.h"

namespace hum {

template <typename Built>
class ProgramShelf {
public:
    static constexpr std::size_t kMost = 8;

    void keep(visual::SceneSpec spec, Built built) {
        shelf_.push_back({std::move(spec), std::move(built)});
        while (shelf_.size() > kMost) shelf_.pop_front();
    }

    std::optional<Built> take(const visual::SceneSpec& spec) {
        for (auto it = shelf_.begin(); it != shelf_.end(); ++it)
            if (it->spec == spec) {
                auto built = std::move(it->built);
                shelf_.erase(it);
                return built;
            }
        return std::nullopt;
    }

    void clear() { shelf_.clear(); }
    std::size_t size() const { return shelf_.size(); }

private:
    struct Entry {
        visual::SceneSpec spec;
        Built built;
    };
    std::deque<Entry> shelf_;
};

}

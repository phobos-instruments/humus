// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace hum {

struct MidiHold {
    std::string organism;
    std::vector<std::string> params;

    bool covers(const std::string& o, const std::string& p) const {
        return o == organism && std::find(params.begin(), params.end(), p) != params.end();
    }
};

class MidiHolds {
public:
    std::shared_ptr<const MidiHold> hold(std::string organism, std::vector<std::string> params) {
        auto made = std::make_shared<const MidiHold>(MidiHold{std::move(organism), std::move(params)});
        holds_.push_back(made);
        return made;
    }

    bool holds(const std::string& organism, const std::string& param) {
        holds_.erase(std::remove_if(holds_.begin(), holds_.end(),
                                    [](const std::weak_ptr<const MidiHold>& w) { return w.expired(); }),
                     holds_.end());
        return std::any_of(holds_.begin(), holds_.end(), [&](const std::weak_ptr<const MidiHold>& w) {
            const auto h = w.lock();
            return h && h->covers(organism, param);
        });
    }

private:
    std::vector<std::weak_ptr<const MidiHold>> holds_;
};

}

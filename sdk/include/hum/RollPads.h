// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <cstddef>
#include <string>

namespace hum {

class RollPads {
public:
    static constexpr int kCount = 6;
    static constexpr double kBeats[kCount] = {0.125, 0.25, 0.5, 1.0, 2.0, 4.0};
    static constexpr const char* kParams[kCount] = {"Roll_1_8", "Roll_1_4", "Roll_1_2", "Roll_1", "Roll_2", "Roll_4"};
    static constexpr const char* kLatchParam = "RollLatch";

    static int padOf(const std::string& param) {
        for (int k = 0; k < kCount; ++k)
            if (param == kParams[k]) return k;
        return -1;
    }

    void press(int pad, bool down, bool latch) {
        if (pad < 0 || pad >= kCount || down == down_[(std::size_t) pad]) return;
        down_[(std::size_t) pad] = down;
        if (down) active_ = latch && active_ == pad ? -1 : pad;
        else if (!latch && active_ == pad) active_ = heldPad();
    }

    void setLatch(bool latch) {
        if (!latch && active_ >= 0 && !down_[(std::size_t) active_]) active_ = heldPad();
    }

    void release() {
        down_.fill(false);
        active_ = -1;
    }

    int active() const { return active_; }
    double beats() const { return active_ >= 0 ? kBeats[active_] : 0.0; }

private:
    int heldPad() const {
        for (int k = kCount - 1; k >= 0; --k)
            if (down_[(std::size_t) k]) return k;
        return -1;
    }

    std::array<bool, kCount> down_{};
    int active_ = -1;
};

}

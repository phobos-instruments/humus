// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <string>

#include "gui/editor/ControlModel.h"
#include "gui/editor/LiveControls.h"
#include "hum/caps/Graph.h"
#include "hum/dsp/DspMath.h"

namespace hum::readout {

class LiveValues {
public:
    static constexpr int kMost = 32;
    static constexpr float kVisibleStep = 0.5f / kMidiMaxF;

    struct Cell {
        std::string label;
        float unit = 0.0f;
        int cc = -1;
    };

    LiveValues(int from, int count, std::string ccParam, std::string strip)
        : from_(std::clamp(from, 0, kMost)), wanted_(std::clamp(count, 0, kMost - from_)),
          ccParam_(std::move(ccParam)), strip_(std::move(strip)) {}

    static std::string labelFor(const std::string& name, const std::string& strip) {
        std::string label = !strip.empty() && name.rfind(strip, 0) == 0 ? name.substr(strip.size()) : name;
        std::replace(label.begin(), label.end(), '/', ' ');
        if (!label.empty()) label[0] = (char) std::toupper((unsigned char) label[0]);
        return label;
    }

    bool poll(ModelHost& host, const std::string& organism) {
        std::array<ControlSource::ControlVal, kMost> vals{};
        auto* src = live::source<ControlSource>(host, organism);
        const int total = src != nullptr ? std::clamp(src->controlValues(vals.data(), kMost), 0, kMost) : 0;
        const int n = std::clamp(total - from_, 0, wanted_);
        const int base = ccParam_.empty() ? -1 : (int) std::lround(control::paramValue(host, organism, ccParam_));
        bool changed = n != count_;
        for (int i = 0; i < n; ++i) {
            const auto& v = vals[(size_t) (from_ + i)];
            Cell fresh{labelFor(live::nameOf(v), strip_), ControlSource::unitOf(v), ccFor(base, from_ + i)};
            auto& cell = cells_[(size_t) i];
            if (changed || cell.label != fresh.label || cell.cc != fresh.cc
                || std::abs(cell.unit - fresh.unit) > kVisibleStep) {
                cell = std::move(fresh);
                changed = true;
            }
        }
        count_ = n;
        return changed;
    }

    int count() const { return count_; }
    const Cell& cell(int i) const { return cells_[(size_t) i]; }

private:
    static int ccFor(int base, int index) {
        if (base < 0) return -1;
        const int cc = base + index;
        return cc <= kMidiMax ? cc : -1;
    }

    const int from_;
    const int wanted_;
    const std::string ccParam_;
    const std::string strip_;
    int count_ = 0;
    std::array<Cell, kMost> cells_{};
};

}

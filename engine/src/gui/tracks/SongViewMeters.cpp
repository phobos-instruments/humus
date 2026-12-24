// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/tracks/SongView.h"

#include <algorithm>

#include "core/graph/CordTrace.h"
#include "core/packs/Categories.h"
#include "core/packs/Roles.h"
#include "gui/style/Colours.h"

namespace hum {

namespace {
constexpr double kLongestGapSeconds = 0.25;
}

bool SongView::recordParamOn(const std::string& node) const {
    if (const auto* cm = host().model().byName(node))
        for (const auto& p : cm->properties)
            if (p.name == "Record") return p.value >= 0.5;
    return false;
}

trackmeter::Source SongView::meterSourceOf(int row) const {
    if (row < 0 || row >= (int) rows_.size()) return {};
    const auto& node = rows_[(size_t) row];
    const auto* cm = host().model().byName(node);
    if (cm == nullptr || !pseudoOwnerLabel(cm->displayClass).empty()) return {};
    const auto* live = host().liveOrganism(node);
    const bool makesNoSound = classHasRole(cm->classRaw, role::kMidiTrack) || (live != nullptr && live->numAudioOutputs() == 0);
    return trackmeter::sourceFor(node, host().nodeRecordsMedia(node), recordParamOn(node), makesNoSound,
                                 cords::midiDestinationOf(host().model(), node));
}

void SongView::pollMeters() {
    const double now = juce::Time::getMillisecondCounterHiRes();
    const double seconds = meterAt_ > 0.0 ? std::min(kLongestGapSeconds, (now - meterAt_) / 1000.0) : 0.0;
    meterAt_ = now;
    for (int row = 0; row < (int) rows_.size(); ++row) {
        const auto source = meterSourceOf(row);
        const float peak = source.node.empty() ? 0.0f
                           : source.input      ? host().nodeInputPeak(source.node)
                                               : host().nodeOutputPeak(source.node);
        if (meters_[rows_[(size_t) row]].take(peak, seconds)) repaintPane(meterBox(row));
    }
}

void SongView::paintRowMeter(juce::Graphics& g, int row) const {
    const auto box = meterBox(row);
    if (box.getHeight() < 6) return;
    const auto it = meters_.find(rows_[(size_t) row]);
    const float fill = it != meters_.end() ? it->second.fill() : 0.0f;
    g.setColour(Palette::background.darker(0.25f));
    g.fillRect(box);
    const auto bar = box.reduced(1);
    const auto heightAt = [&](float f) { return juce::roundToInt(f * (float) bar.getHeight()); };
    const auto band = [&](float from, float to, juce::Colour colour) {
        if (fill <= from) return;
        const int top = bar.getBottom() - heightAt(std::min(fill, to));
        const int bottom = bar.getBottom() - heightAt(from);
        g.setColour(colour);
        g.fillRect(bar.getX(), top, bar.getWidth(), bottom - top);
    };
    band(0.0f, trackmeter::kCautionFrom, ink::state::ok);
    band(trackmeter::kCautionFrom, trackmeter::kDangerFrom, ink::state::caution);
    band(trackmeter::kDangerFrom, 1.0f, ink::state::danger);
    if (it != meters_.end() && it->second.clipped()) {
        g.setColour(ink::state::danger);
        g.fillRect(bar.withHeight(2));
    }
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/graph/AudioGraph.h"

#include <algorithm>
#include <cstddef>

#include "core/graph/RtWord.h"

namespace hum {

namespace {

std::size_t noteKey(const MidiEvent& e) {
    return (std::size_t) (e.data[0] & 0x0F) * 128 + (std::size_t) (e.data[1] & 0x7F);
}

bool isNote(const MidiEvent& e) {
    const int kind = e.data[0] & 0xF0;
    return e.size >= 3 && (kind == 0x90 || kind == 0x80);
}

bool startsANote(const MidiEvent& e) { return (e.data[0] & 0xF0) == 0x90 && e.data[2] > 0; }

}

void AudioGraph::setNodeSilenced(int node, bool silenced) {
    if (node < 0 || node >= (int) nodes_.size()) return;
    rtStoreWord(nodes_[(std::size_t) node].silenced, silenced);
}

bool AudioGraph::nodeSilenced(int node) const {
    return node >= 0 && node < (int) nodes_.size() && rtLoadWord(nodes_[(std::size_t) node].silenced);
}

void AudioGraph::fadeSilenced(Node& nd, std::vector<std::vector<float>>& bufs, int channels, int numSamples) {
    const float target = rtLoadWord(nd.silenced) ? 0.0f : 1.0f;
    if (!nd.loudnessKnown) {
        nd.loudness = target;
        nd.loudnessKnown = true;
    }
    if (nd.loudness == 1.0f && target == 1.0f) return;
    const float step = target > nd.loudness ? bypassStep_ : -bypassStep_;
    float at = nd.loudness;
    for (int i = 0; i < numSamples; ++i) {
        at = std::clamp(at + step, 0.0f, 1.0f);
        for (int ch = 0; ch < channels; ++ch) bufs[(std::size_t) ch][(std::size_t) i] *= at;
    }
    nd.loudness = at;
}

int AudioGraph::withholdNotes(Node& nd, MidiEvent* events, int count) {
    const bool silenced = rtLoadWord(nd.silenced);
    if (!silenced && nd.withheldCount == 0) return count;
    int kept = 0;
    for (int i = 0; i < count; ++i) {
        const MidiEvent& e = events[i];
        if (isNote(e)) {
            auto held = nd.withheld[noteKey(e)];
            const bool starts = startsANote(e);
            const bool drop = starts ? silenced : (bool) held;
            const bool keepsHold = starts && silenced;
            nd.withheldCount += (int) keepsHold - (int) (bool) held;
            held = keepsHold;
            if (drop) continue;
        }
        events[kept++] = e;
    }
    return kept;
}

void AudioGraph::withholdOutgoing(Node& nd) {
    for (int p = 0; p < nd.midiOuts; ++p) {
        auto& count = nd.midiOutCount[(std::size_t) p];
        count = withholdNotes(nd, nd.midiOut[(std::size_t) p].data(), count);
    }
}

}

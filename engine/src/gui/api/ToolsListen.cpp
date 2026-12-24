// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <cmath>

#include "gui/api/ToolInput.h"

namespace hum {

void ToolRunner::measurePeaksAsync(std::function<void(const std::map<std::string, float>&)> done) {
    auto peaks = std::make_shared<std::map<std::string, float>>();
    for (const auto& cm : host_.model().organisms) host_.takeHeldPeak(cm.name);
    startTicker(kPeakTickMs, kPeakTicks,
                  [this, peaks] {
                      for (const auto& cm : host_.model().organisms) {
                          auto& mx = (*peaks)[cm.name];
                          mx = std::max(mx, host_.takeHeldPeak(cm.name));
                      }
                  },
                  [peaks, done] { done(*peaks); });
}

juce::String ToolRunner::levelsJson(const std::map<std::string, float>& peaksIn) {
    auto peaks = peaksIn;
    juce::Array<juce::var> nodes;
    for (const auto& cm : host_.model().organisms) {
        const float pk = peaks[cm.name];
        auto* n = new juce::DynamicObject();
        n->setProperty("name", juce::String(cm.name));
        n->setProperty("peak", std::round(pk * 1000.0f) / 1000.0);
        n->setProperty("db", pk > 0.0001f
                                 ? std::round(20.0 * std::log10((double) pk) * 10.0) / 10.0
                                 : -80.0);
        nodes.add(juce::var(n));
    }
    auto* root = new juce::DynamicObject();
    root->setProperty("window_ms", 600);
    root->setProperty("note", "linear peak, 1.0 = full scale; the node feeding "
                              "SoundOut at or above 1.0 is clipping");
    root->setProperty("nodes", nodes);
    return toolinput::jsonText(juce::var(root));
}

juce::String ToolRunner::spectrumJsonFromCapture(double sr) {
    constexpr int kOrder = 12, kSize = 1 << kOrder;
    juce::dsp::FFT fft(kOrder);
    std::vector<float> frame((size_t) kSize * 2), window((size_t) kSize),
        mags((size_t) kSize / 2);
    for (int i = 0; i < kSize; ++i)
        window[(size_t) i] = 0.5f
            - 0.5f * std::cos(juce::MathConstants<float>::twoPi * (float) i / (kSize - 1));

    juce::Array<juce::var> nodes;
    std::vector<float> captured;
    for (const auto& cm : host_.model().organisms) {
        const int n = host_.copyNodeCapture(cm.name, captured);
        const float* d = captured.data();
        if (n < kSize) continue;
        std::fill(mags.begin(), mags.end(), 0.0f);
        int frames = 0;
        for (int off = 0; off + kSize <= n; off += kSize / 2) {
            for (int i = 0; i < kSize; ++i) frame[(size_t) i] = d[off + i] * window[(size_t) i];
            std::fill(frame.begin() + kSize, frame.end(), 0.0f);
            fft.performFrequencyOnlyForwardTransform(frame.data());
            for (int i = 0; i < kSize / 2; ++i) mags[(size_t) i] += frame[(size_t) i];
            ++frames;
        }
        if (frames == 0) continue;
        const float scale = 4.0f / ((float) frames * (float) kSize);
        for (auto& m : mags) m *= scale;
        const auto db = spectrum::bandDb(mags.data(), kSize / 2, sr);
        auto* bandsObj = new juce::DynamicObject();
        for (size_t b = 0; b < db.size(); ++b)
            bandsObj->setProperty(spectrum::bands()[b].name, std::round(db[b] * 10.0) / 10.0);
        auto* node = new juce::DynamicObject();
        node->setProperty("name", juce::String(cm.name));
        node->setProperty("bands", juce::var(bandsObj));
        nodes.add(juce::var(node));
    }
    auto* root = new juce::DynamicObject();
    root->setProperty("note", "band RMS in dB (0 = full-scale sine, -80 = silent); "
                              "two nodes loud in the same band are masking each other");
    root->setProperty("nodes", nodes);
    return toolinput::jsonText(juce::var(root));
}

}

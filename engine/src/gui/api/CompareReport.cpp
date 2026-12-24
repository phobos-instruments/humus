// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/CompareReport.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "gui/api/ToolInput.h"

namespace hum::comparereport {

namespace {

using match::MixFingerprint;
using toolinput::object;

constexpr double kTenth = 10.0;
constexpr double kHalfOctave = 0.5;
constexpr double kLevelFromHz = 250.0;
constexpr double kLevelToHz = 4000.0;
constexpr double kQuietUnderLevelDb = 60.0;
constexpr double kWorthSayingDb = 1.5;
constexpr int kMostSaid = 3;
constexpr double kMonoUnderDb = -100.0;
constexpr double kPlainWeight = 12.0;

struct Octave {
    const char* name;
    double hz;
};

constexpr std::array<Octave, 10> kOctaves{{{"31", 31.5}, {"63", 63.0}, {"125", 125.0}, {"250", 250.0}, {"500", 500.0},
                                           {"1k", 1000.0}, {"2k", 2000.0}, {"4k", 4000.0}, {"8k", 8000.0}, {"16k", 16000.0}}};

double tenth(double v) { return std::round(v * kTenth) / kTenth; }

std::vector<std::pair<const Octave*, double>> byOctave(const std::vector<double>& centersHz, const std::vector<double>& db,
                                                       const std::vector<bool>& heard) {
    std::vector<std::pair<const Octave*, double>> out;
    for (const auto& o : kOctaves) {
        double sum = 0.0;
        int counted = 0;
        for (std::size_t b = 0; b < centersHz.size() && b < db.size(); ++b)
            if (heard[b] && std::fabs(std::log2(centersHz[b] / o.hz)) <= kHalfOctave) {
                sum += db[b];
                ++counted;
            }
        if (counted > 0) out.emplace_back(&o, sum / counted);
    }
    return out;
}

juce::var octavesJson(const std::vector<std::pair<const Octave*, double>>& octaves) {
    auto* o = new juce::DynamicObject();
    for (const auto& [octave, db] : octaves) o->setProperty(octave->name, tenth(db));
    return juce::var(o);
}

std::vector<std::pair<const Octave*, double>> toneShape(const match::BandSpectrum& s) {
    double sum = 0.0;
    int counted = 0;
    for (std::size_t b = 0; b < s.centersHz.size(); ++b)
        if (s.centersHz[b] >= kLevelFromHz && s.centersHz[b] <= kLevelToHz && s.midDb[b] > match::kQuietBandDb) {
            sum += s.midDb[b];
            ++counted;
        }
    const double level = counted > 0 ? sum / counted : 0.0;
    std::vector<double> shape(s.midDb.size(), 0.0);
    std::vector<bool> heard(s.midDb.size(), false);
    for (std::size_t b = 0; b < s.midDb.size(); ++b) {
        heard[b] = counted > 0 && s.midDb[b] > level - kQuietUnderLevelDb;
        shape[b] = s.midDb[b] - level;
    }
    return byOctave(s.centersHz, shape, heard);
}

juce::var both(double reference, double mix) { return object({{"reference", tenth(reference)}, {"mix", tenth(mix)}}); }

juce::String signedDb(double db) { return juce::String(std::fabs(db), 1) + " dB"; }

}

juce::var soundJson(const MixFingerprint& sound) {
    return object({{"loudness_lufs", tenth(sound.loudness.integratedLufs)},
                   {"loudness_range_lu", tenth(sound.loudness.rangeLu)},
                   {"loudest_moment_lufs", tenth(sound.loudness.shortTermHighLufs)},
                   {"peak_db", tenth(sound.loudness.peakDb)},
                   {"crest_db", tenth(sound.crestDb)},
                   {"width_db", tenth(sound.widthDb)},
                   {"low_width_db", tenth(sound.lowWidthDb)},
                   {"tone_db", octavesJson(toneShape(sound.spectrum))}});
}

juce::var differencesJson(const MixFingerprint& reference, const MixFingerprint& mix, const match::MatchPlan& plan) {
    const std::vector<bool> heard(plan.toneTargetDb.size(), true);
    return object({{"loudness_lufs", both(reference.loudness.integratedLufs, mix.loudness.integratedLufs)},
                   {"loudness_range_lu", both(reference.loudness.rangeLu, mix.loudness.rangeLu)},
                   {"peak_db", both(reference.loudness.peakDb, mix.loudness.peakDb)},
                   {"crest_db", both(reference.crestDb, mix.crestDb)},
                   {"width_db", both(reference.widthDb, mix.widthDb)},
                   {"low_width_db", both(reference.lowWidthDb, mix.lowWidthDb)},
                   {"tone_gap_db", octavesJson(byOctave(reference.spectrum.centersHz, plan.toneTargetDb, heard))}});
}

juce::var startingPointJson(const match::MatchPlan& plan) {
    const auto& e = plan.eq;
    juce::Array<juce::var> bells;
    bells.add(object({{"hz", tenth(e.bell1Hz)}, {"bandwidth_hz", tenth(e.bell1BandwidthHz)}, {"db", tenth(e.bell1Db)}}));
    bells.add(object({{"hz", tenth(e.bell2Hz)}, {"bandwidth_hz", tenth(e.bell2BandwidthHz)}, {"db", tenth(e.bell2Db)}}));
    const auto& c = plan.compressor;
    const juce::var compressor = c.active ? object({{"threshold_db", tenth(c.thresholdDb)}, {"ratio", tenth(c.ratio)},
                                                    {"attack_ms", tenth(c.attackMs)}, {"release_ms", tenth(c.releaseMs)},
                                                    {"knee_db", tenth(c.kneeDb)}, {"mix", tenth(c.mix)}})
                                          : juce::var("none: the mix's peaks are no wilder than the reference's");
    return object({{"eq", object({{"low_shelf", object({{"hz", tenth(e.lowHz)}, {"db", tenth(e.lowDb)}})},
                                  {"bells", bells},
                                  {"high_shelf", object({{"hz", tenth(e.highHz)}, {"db", tenth(e.highDb)}})}})},
                   {"compressor", compressor},
                   {"limiter", object({{"gain_db", tenth(plan.limiter.gainDb)}, {"ceiling_db", tenth(plan.limiter.ceilingDb)}})},
                   {"width", object({{"width", tenth(plan.width.width)}, {"mono_bass_hz", tenth(plan.width.monoBassHz)}})}});
}

juce::StringArray biggest(const MixFingerprint& reference, const MixFingerprint& mix, const match::MatchPlan& plan) {
    std::vector<std::pair<double, juce::String>> said;
    const double louder = reference.loudness.integratedLufs - mix.loudness.integratedLufs;
    said.emplace_back(std::fabs(louder) / 2.0, "the mix is " + juce::String(std::fabs(louder), 1) + " LU "
                                                    + (louder > 0.0 ? "quieter" : "louder") + " than the reference");
    const double crest = reference.crestDb - mix.crestDb;
    said.emplace_back(std::fabs(crest), crest > 0.0 ? "the mix is more squashed: the reference's peaks stand " + signedDb(crest)
                                                          + " further above its level"
                                                    : "the mix is less compressed: its peaks stand " + signedDb(crest)
                                                          + " further above its level than the reference's");
    if (plan.mixIsMono) {
        if (reference.widthDb > kMonoUnderDb) said.emplace_back(kPlainWeight, "the mix is mono and the reference is stereo");
    } else {
        const double wider = reference.widthDb - mix.widthDb;
        said.emplace_back(std::fabs(wider), "the reference is " + juce::String(wider > 0.0 ? "wider" : "narrower")
                                                + ": its sides sit " + signedDb(wider) + (wider > 0.0 ? " louder" : " quieter")
                                                + " against its middle than the mix's");
    }
    const double lowWider = mix.lowWidthDb - reference.lowWidthDb;
    if (lowWider > 0.0)
        said.emplace_back(std::min(lowWider, kPlainWeight),
                          reference.lowWidthDb <= kMonoUnderDb ? juce::String("the reference's low end is mono and the mix's is not")
                                                               : "the mix's low end is wider than the reference's by " + signedDb(lowWider));
    const std::vector<bool> heard(plan.toneTargetDb.size(), true);
    for (const auto& [octave, gap] : byOctave(reference.spectrum.centersHz, plan.toneTargetDb, heard))
        said.emplace_back(std::fabs(gap), "around " + juce::String(octave->name) + " Hz the mix is " + signedDb(gap)
                                              + (gap > 0.0 ? " under" : " over") + " the reference, against its own level");
    std::stable_sort(said.begin(), said.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    juce::StringArray out;
    for (const auto& [weight, line] : said)
        if (weight >= kWorthSayingDb && out.size() < kMostSaid) out.add(line);
    if (out.isEmpty()) out.add("the mix is already close to the reference");
    return out;
}

}

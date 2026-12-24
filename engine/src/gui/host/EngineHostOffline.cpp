// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/EngineHost.h"
#include "core/packs/Categories.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "hum/CameraCapture.h"
#include "hum/SerialPort.h"
#include "core/graph/GraphIo.h"
#include "core/graph/SongTracks.h"
#include "core/packs/ClassString.h"
#include "core/plugins/PluginHost.h"
#include "core/net/LinkChase.h"
#include "core/packs/Roles.h"
#include "gui/app/AppSettings.h"
#include "gui/common/Localisation.h"
#include "io/PatchLoader.h"
#include "io/WavWriter.h"
#include "hum/caps/Audio.h"
#include "hum/dsp/DspMath.h"

namespace hum {

bool EngineHost::asyncPluginsReady() {
    std::map<std::string, int> wanted;
    for (const auto& c : model_.organisms)
        if (isPluginKind(c.kind)) ++wanted[c.classRaw];
    auto& plugins = PluginHost::instance();
    bool ready = true;
    for (const auto& [cls, count] : wanted)
        if (const auto desc = plugins.descriptionFor(cls); desc != nullptr && plugins.createsOnlyAsync(*desc))
            ready = plugins.prepareAsync(cls, *desc, count) && ready;
    return ready;
}

bool EngineHost::openOfflineSound(OfflineSound& made, std::string& error, const PatchDocumentModel* from) {
    const auto& model = from != nullptr ? *from : model_;
    made.graph = std::make_unique<AudioGraph>();
    if (!buildGraph(model, *made.graph, error)) {
        made.graph.reset();
        return false;
    }
    made.graph->prepare(sampleRate_, block_, model.clock.tempo);
    primeNoteTracks(*made.graph, model);
    made.tap = findMasterTap(*made.graph);
    if (made.tap == nullptr) {
        error = tr("engine-host.patch-has-no-soundout", "patch has no SoundOut").toStdString();
        made.graph.reset();
        return false;
    }
    return true;
}

bool EngineHost::renderOfflineSound(OfflineSound& made, double fromSeconds, double toSeconds,
                                    const SoundSink& sink, std::string& error) {
    if (made.graph == nullptr || made.tap == nullptr) {
        error = tr("engine-host.nothing-to-render", "nothing to render").toStdString();
        return false;
    }
    if (toSeconds <= fromSeconds) {
        error = tr("engine-host.that-range-is-empty", "that range is empty").toStdString();
        return false;
    }
    const juce::ScopedNoDenormals noDenormals;
    auto& g = *made.graph;
    auto* so = made.tap;
    const int64_t skip = (int64_t) (std::max(0.0, fromSeconds) * sampleRate_);
    const int64_t total = (int64_t) (toSeconds * sampleRate_);
    const bool atPorts = !made.ports.empty();
    const int channels = atPorts ? (int) made.ports.size() : so->channels();
    std::vector<const float*> ptrs((size_t) channels);
    int64_t done = 0;
    while (done < total) {
        const int n = (int) std::min<int64_t>(block_, total - done);
        g.processBlock(n);
        const int madeNow = atPorts ? n : so->lastBlockLength();
        const int64_t from = std::max<int64_t>(0, skip - done);
        if (from < madeNow) {
            for (int c = 0; c < channels; ++c) {
                const auto* data = atPorts ? g.outputData(made.ports[(size_t) c].first, made.ports[(size_t) c].second)
                                           : so->channelData(c);
                ptrs[(size_t) c] = data + from;
            }
            if (!sink(ptrs.data(), channels, madeNow - (int) from)) {
                error = tr("engine-host.the-bounce-was-stopped", "the bounce was stopped").toStdString();
                return false;
            }
        }
        done += n;
    }
    return true;
}

AssistantHost::OfflineRender EngineHost::openOfflineRenderOf(const ModelChange& change, std::string& error) {
    auto copy = std::make_shared<PatchDocumentModel>(model_);
    if (change) change(*copy);
    auto made = std::make_shared<OfflineSound>();
    if (!openOfflineSound(*made, error, copy.get())) return {};
    return [this, made, copy](double from, double to, const OfflineSink& sink, std::string& why) {
        return renderOfflineSound(*made, from, to, sink, why);
    };
}

AssistantHost::OfflineRender EngineHost::openOfflineRenderAt(const Ports& ports, std::string& error) {
    auto made = std::make_shared<OfflineSound>();
    if (!openOfflineSound(*made, error)) return {};
    for (const auto& [node, outlet] : ports) {
        const int index = made->graph->indexOf(node);
        if (index < 0 || made->graph->outputData(index, outlet) == nullptr) {
            error = "'" + node + "' has no audio outlet " + std::to_string(outlet + 1) + " to measure";
            return {};
        }
        made->ports.emplace_back(index, outlet);
    }
    if (made->ports.empty()) {
        error = "there is no audio outlet to measure";
        return {};
    }
    return [this, made](double from, double to, const OfflineSink& sink, std::string& why) {
        return renderOfflineSound(*made, from, to, sink, why);
    };
}

AssistantHost::OfflineRender EngineHost::openOfflineRender(std::string& error) {
    auto made = std::make_shared<OfflineSound>();
    if (!openOfflineSound(*made, error)) return {};
    return [this, made](double from, double to, const OfflineSink& sink, std::string& why) {
        return renderOfflineSound(*made, from, to, sink, why);
    };
}

bool EngineHost::renderRange(double fromSeconds, double toSeconds, const SoundSink& sink,
                             std::string& error) {
    OfflineSound made;
    return openOfflineSound(made, error)
           && renderOfflineSound(made, fromSeconds, toSeconds, sink, error);
}

bool EngineHost::renderToFile(const std::string& path, double seconds, std::string& error) {
    std::vector<std::vector<float>> buf;
    const bool made = renderRange(0.0, seconds,
                                  [&buf](const float* const* in, int channels, int n) {
        if (buf.empty()) buf.resize((size_t) channels);
        for (int c = 0; c < channels; ++c)
            buf[(size_t) c].insert(buf[(size_t) c].end(), in[c], in[c] + n);
        return true;
    }, error);
    if (!made) return false;
    if (!writeSound(path, buf, sampleRate_)) {
        error = tr("engine-host.could-not-write", "could not write {path}", {{"path", juce::String(path)}}).toStdString();
        return false;
    }
    return true;
}

bool EngineHost::startMixRecording(const std::string& path, std::string& error) {
    const AudioLock::Scope sl(lock_);
    if (mixWriter_.active()) mixWriter_.stop();
    const double sr = sampleRate_ > 0.0 ? sampleRate_ : kDefaultSampleRate;
    if (!mixWriter_.start(path, 2, sr, false)) {
        error = tr("engine-host.could-not-open-for-recording", "could not open {path} for recording",
                   {{"path", juce::String(path)}}).toStdString();
        return false;
    }
    mixRecording_.store(true);
    return true;
}

void EngineHost::stopMixRecording() {
    const AudioLock::Scope sl(lock_);
    mixRecording_.store(false);
    mixWriter_.stop();
}

void EngineHost::primeOffline(int blocks) {
    const AudioLock::Scope sl(lock_);
    if (!graph_ || blocks <= 0) return;
    const juce::ScopedNoDenormals noDenormals;
    takeTransportRequests();
    const std::int64_t pos = graph_->transport().samplePosition();
    const double beats = graph_->transport().beats();
    for (int i = 0; i < blocks; ++i) graph_->processBlock(block_);
    graph_->transport().restorePosition(pos, beats);
    publishClock();
}

}

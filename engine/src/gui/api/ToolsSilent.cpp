// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "core/assistant/SongUnits.h"
#include "gui/api/CordWalk.h"

namespace hum {

namespace {

constexpr double kBarsListened = 4.0;
constexpr float kAudible = 1.0e-4f;
constexpr int kMostOutlets = 8;

class ListenJob : public juce::Thread {
public:
    using Finished = std::function<void(std::vector<bool>)>;

    ListenJob(AssistantHost::OfflineRender render, std::vector<std::size_t> boxOfPort, std::size_t boxes, double fromSeconds,
              double toSeconds, Finished finished)
        : juce::Thread("listen-for-silence"), render_(std::move(render)), boxOfPort_(std::move(boxOfPort)), heard_(boxes, false),
          from_(fromSeconds), to_(toSeconds), finished_(std::move(finished)) {}

    void run() override {
        bool cut = false;
        std::string error;
        const bool made = render_(from_, to_, [this, &cut](const float* const* in, int channels, int n) {
            for (std::size_t c = 0; c < boxOfPort_.size() && (int) c < channels; ++c)
                if (!heard_[boxOfPort_[c]])
                    heard_[boxOfPort_[c]] = std::any_of(in[c], in[c] + n, [](float v) { return std::abs(v) > kAudible; });
            cut = threadShouldExit() || std::all_of(heard_.begin(), heard_.end(), [](bool h) { return h; });
            return !cut;
        }, error);
        if (!made && !cut) std::fill(heard_.begin(), heard_.end(), true);
        finished_(heard_);
    }

private:
    AssistantHost::OfflineRender render_;
    std::vector<std::size_t> boxOfPort_;
    std::vector<bool> heard_;
    double from_, to_;
    Finished finished_;
};

bool soundsFromOutside(const std::string& cls) {
    return classHasRole(cls, role::kAudioIn) || classHasRole(cls, role::kMasterIn) || classHasRole(cls, role::kAudioTrack);
}

}

bool ToolRunner::sendsToNobody(const std::string& node) {
    const auto& cm = *host_.model().byName(node);
    if (host_.outletsOf(node) > 0 || host_.midiOutletsOf(node) == 0 || classHasRole(cm.classRaw, role::kMidiIn)) return false;
    for (const auto& r : host_.controlRoutes())
        if (r.source == node) return false;
    return !cordwalk::leaves(host_.model().midiConnections, node) || (ownGridOf(node) != OwnGrid::None && !ownGridPlays(node));
}

bool ToolRunner::shouldSound(const std::string& node, const std::set<std::string>& watched, const std::set<std::string>& joined) {
    const auto& model = host_.model();
    const auto& cm = *model.byName(node);
    if (joined.count(node) == 0 || host_.outletsOf(node) == 0 || soundsFromOutside(cm.classRaw) || host_.nodeRecordsAudio(node)) return false;
    if (node == masterNode() || !cordwalk::sourcesOf(model.connections, node).empty()) return false;
    const auto players = cordwalk::leadingTo(model.midiConnections, node);
    return std::all_of(players.begin(), players.end(), [&](const std::string& p) {
        const auto* player = model.byName(p);
        return watched.count(p) > 0 && player != nullptr && !classHasRole(player->classRaw, role::kMidiIn) && !comesInLater(p);
    });
}

bool ToolRunner::comesInLater(const std::string& node) {
    const auto listenedTicks = songunits::ticksOfBeats(songunits::beatOfBar(host_.automation().meterMap(), songunits::kFirstBar + kBarsListened));
    const auto clips = host_.clips().list(node);
    return std::any_of(clips.begin(), clips.end(), [listenedTicks](const auto& c) { return !c.hasMedia() && c.startTick >= listenedTicks; });
}

bool ToolRunner::carriesSound(const std::string& node) {
    const auto* cm = host_.model().byName(node);
    return host_.inletsOf(node) > 0 && cm != nullptr && !holdsNoSound(node) && !takesNotes(node);
}

void ToolRunner::silentAmong(const std::set<std::string>& watched, std::function<void(std::vector<SilentBox>)> done) {
    const auto joined = cordwalk::leadingTo(host_.model().connections, masterNode());
    std::vector<SilentBox> unsent;
    std::vector<std::string> listened;
    AssistantHost::Ports ports;
    std::vector<std::size_t> boxOfPort;
    for (const auto& name : watched) {
        if (host_.model().byName(name) == nullptr) continue;
        if (sendsToNobody(name)) unsent.push_back(whySilent(name));
        if (!shouldSound(name, watched, joined) || carriesSound(name)) continue;
        for (int o = 0; o < std::min(host_.outletsOf(name), kMostOutlets); ++o) {
            ports.emplace_back(name, o);
            boxOfPort.push_back(listened.size());
        }
        listened.push_back(name);
    }
    std::string error;
    auto render = listened.empty() || rendering() ? AssistantHost::OfflineRender{} : host_.openOfflineRenderAt(ports, error);
    if (!render) {
        done(std::move(unsent));
        return;
    }
    const auto secondsAt = secondsOfBars();
    auto finished = [this, alive = alive_, listened, unsent, done = std::move(done)](std::vector<bool> heard) {
        juce::MessageManager::callAsync([this, alive, listened, unsent, done, heard] {
            if (!*alive) return;
            jobRunning_ = false;
            auto silent = unsent;
            for (std::size_t i = 0; i < listened.size(); ++i)
                if (!heard[i] && host_.model().byName(listened[i]) != nullptr) silent.push_back(whySilent(listened[i]));
            done(std::move(silent));
        });
    };
    startJob(std::make_unique<ListenJob>(std::move(render), std::move(boxOfPort), listened.size(), secondsAt(songunits::kFirstBar),
                                         secondsAt(songunits::kFirstBar + kBarsListened), std::move(finished)));
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/MainComponent.h"

#include <cmath>

#include "core/app/AppPaths.h"
#include "gui/tracks/TracksPane.h"

namespace hum {

namespace {

constexpr int kSecondsPerMinute = 60;

juce::String aboutHowLong(double seconds) {
    const int s = juce::roundToInt(std::ceil(seconds));
    if (s < kSecondsPerMinute)
        return tr("build-demo.about-seconds", "about {seconds} s", {{"seconds", juce::String(s)}});
    return tr("build-demo.about-minutes", "about {minutes}:{seconds}",
              {{"minutes", juce::String(s / kSecondsPerMinute)},
               {"seconds", juce::String(s % kSecondsPerMinute).paddedLeft('0', 2)}});
}

SongView::NewTrack newTrackFor(BuildDemo::TrackKind kind) {
    switch (kind) {
        case BuildDemo::TrackKind::Audio: return SongView::NewTrack::Audio;
        case BuildDemo::TrackKind::Video: return SongView::NewTrack::Video;
        case BuildDemo::TrackKind::Midi:  break;
    }
    return SongView::NewTrack::Midi;
}

}

BuildDemo& MainComponent::buildDemo() {
    if (buildDemo_ == nullptr) {
        BuildDemo::Hooks hooks;
        hooks.addTrackButton = [this]() -> std::optional<juce::Point<int>> {
            if (tracksPane_ == nullptr || !tracksPane_->isShowing()) return std::nullopt;
            return tracksPane_->addTrackButtonScreenPoint();
        };
        hooks.openTrackMenu = [this] {
            if (tracksPane_ != nullptr && tracksPane_->isShowing()) tracksPane_->openAddTrackMenu();
        };
        hooks.makeTrack = [this](BuildDemo::TrackKind kind) {
            return tracksPane_ != nullptr ? tracksPane_->makeTrack(newTrackFor(kind)) : std::string();
        };
        hooks.finish = [this] { finishBuildDemo(); };
        buildDemo_ = std::make_unique<BuildDemo>(host_, *canvas_, *propsPane_, std::move(hooks));
    }
    return *buildDemo_;
}

juce::PopupMenu MainComponent::buildDemoMenu(int firstId) {
    juce::PopupMenu m;
    const juce::File patch(currentFile_);
    if (!patch.existsAsFile() || (buildDemo_ != nullptr && buildDemo_->running())) return m;
    BuildDemo probe(host_, *canvas_, *propsPane_, {});
    std::string error;
    const bool planned = probe.plan(pathOf(patch), error);
    for (int i = 0; i < (int) kBuildDemoSpeeds.size(); ++i) {
        const double speed = kBuildDemoSpeeds[(size_t) i];
        auto label = juce::String(speed, speed == std::floor(speed) ? 0 : 1) + "x";
        if (planned) label << " - " << aboutHowLong(probe.plannedSeconds(speed));
        m.addItem(firstId + i, label);
    }
    return m;
}

void MainComponent::runBuildDemo(const juce::File& patch, double speed) {
    if (!patch.existsAsFile()) return;
    confirmDiscardThenRun([this, patch, speed] {
        host_.stop();
        newPatchImpl();
        buildDemoFile_ = patch;
        std::string error;
        if (!buildDemo().plan(pathOf(patch), error)) {
            notifyError(tr("build-demo.failed", "Could not build the demo: {reason}",
                           {{"reason", juce::String(error)}}));
            return;
        }
        buildDemo().run(speed);
    });
}

void MainComponent::finishBuildDemo() {
    juce::MessageManager::callAsync([safe = juce::Component::SafePointer<MainComponent>(this)] {
        if (safe == nullptr) return;
        safe->openFileAt(safe->buildDemoFile_);
    });
}

}

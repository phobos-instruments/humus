// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "plugin/SessionLoops.h"

#include <utility>

#include "core/app/AppPaths.h"
#include "core/project/DawProject.h"
#include "gui/host/EngineHost.h"

namespace hum {

namespace {

constexpr int kInstanceChars = 8;

std::string freshInstance() { return juce::Uuid().toString().substring(0, kInstanceChars).toStdString(); }

}

SessionLoops::SessionLoops(DocumentSource dawDocument)
    : dawDocument_(std::move(dawDocument)), instance_(freshInstance()) {}

void SessionLoops::restore(const PluginSession& session) {
    if (!session.instanceId.empty()) instance_ = session.instanceId;
    keptFor_ = session.dawDocument;
    movedFrom_ = daw::projectFolderOf(session.dawDocument);
    restoredAt_ = juce::Time::getMillisecondCounter();
}

std::string SessionLoops::folder() const {
    const auto project = daw::projectFolderOf(dawDocument_());
    if (!project.empty()) return daw::loopsFolderIn(project, instance_);
    return pathOf(userRecordingsDir().getChildFile(daw::kUnsavedLoopsFolder).getChildFile(juce::String(instance_)));
}

void SessionLoops::keep(EngineHost& host) {
    keptFor_ = dawDocument_();
    host.keepSessionAudioIn(folder());
}

void SessionLoops::settle(EngineHost& host) {
    if (movedFrom_.empty()) return;
    const auto now = daw::projectFolderOf(dawDocument_());
    if (!now.empty() && now != movedFrom_) host.rebaseMissingMedia(movedFrom_, now);
    if (!now.empty() || juce::Time::getMillisecondCounter() - restoredAt_ > kSettleMs) movedFrom_.clear();
}

void SessionLoops::describe(PluginSession& session) const {
    session.instanceId = instance_;
    session.dawDocument = keptFor_;
}

}

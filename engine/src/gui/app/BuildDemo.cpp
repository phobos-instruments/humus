// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/BuildDemo.h"
#include "gui/app/BuildDemoClasses.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/packs/Categories.h"
#include "core/packs/ClassString.h"
#include "core/packs/Roles.h"
#include "gui/host/EngineHost.h"
#include "gui/patcher/PatcherCanvas.h"
#include "gui/patcher/PickerSeat.h"
#include "gui/properties/PropertiesPane.h"

namespace hum {

namespace {

constexpr int kFrameHz = 60;
constexpr double kWaitMs = 1500.0;
constexpr double kMenuRowPx = 24.0;
const juce::Point<int> kMenuFirstItem{56, 13};
const juce::Point<int> kBoxGrip{20, 12};

float easeInOut(float t) { return t < 0.5f ? 2.0f * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) / 2.0f; }

juce::Point<int> between(juce::Point<int> a, juce::Point<int> b, float t) {
    return a + ((b - a).toFloat() * t).roundToInt();
}

bool onCanvas(const OrganismModel& c) {
    return c.name.find('/') == std::string::npos && !juce::String(c.classRaw).endsWith("PseudoSP");
}

bool hasRole(const std::string& savedClass, std::string_view role) {
    const auto withRole = classWithRole(role);
    return !withRole.empty() && canonicalClass(savedClass) == canonicalClass(withRole);
}

}

BuildDemo::BuildDemo(EngineHost& host, PatcherCanvas& canvas, PropertiesPane& props, Hooks hooks)
    : host_(host), canvas_(canvas), props_(props), hooks_(std::move(hooks)) {}

BuildDemo::~BuildDemo() { stopTimer(); }

void BuildDemo::pointTo(juce::Point<int> p) const {
    if (hooks_.pointTo) hooks_.pointTo(p);
    else juce::Desktop::setMousePosition(p);
}

juce::Point<int> BuildDemo::pointer() { return juce::Desktop::getMousePosition(); }

bool BuildDemo::plan(const std::string& patchPath, std::string& error) {
    stop();
    target_ = {};
    if (!parsePatchFile(patchPath, target_, error)) return false;
    positions_.clear();
    for (const auto& v : target_.views) positions_[v.organismName] = {v.patcherX, v.patcherY};

    std::vector<buildscript::Box> boxes;
    for (const auto& c : target_.organisms)
        if (const auto at = positions_.find(c.name); at != positions_.end() && onCanvas(c))
            boxes.push_back({c.name, c.classRaw, at->second.x, at->second.y, builddemo::isOutboard(c.classRaw)});
    cords_.clear();
    for (const auto& c : target_.connections)
        cords_.push_back({buildscript::CordKind::Audio, c.src, c.srcOutlet, c.dst, c.dstInlet});
    for (const auto& c : target_.midiConnections)
        cords_.push_back({buildscript::CordKind::Midi, c.src, c.srcOutlet, c.dst, c.dstInlet});
    for (const auto& c : target_.videoConnections)
        cords_.push_back({buildscript::CordKind::Video, c.src, c.srcOutlet, c.dst, c.dstInlet});

    claimed_.clear();
    levels_.clear();
    queue(700);
    for (const auto& step : buildscript::buildOrder(boxes, cords_)) queueBox(step);
    queueFinish();
    return true;
}

double BuildDemo::plannedSeconds(double speed) const {
    double ms = 0.0;
    for (const auto& b : beats_) ms += b.until ? b.ms : b.ms / std::max(0.1, speed);
    return ms / 1000.0;
}

void BuildDemo::run(double speed) {
    speed_ = std::max(0.1, speed);
    inBeat_ = false;
    host_.adoptPatchLayer(target_);
    startTimerHz(kFrameHz);
}

void BuildDemo::stop() {
    stopTimer();
    beats_.clear();
    inBeat_ = false;
    canvas_.hideGhostCord();
    juce::PopupMenu::dismissAllActiveMenus();
    DrivablePicker::dismissOpen();
}

void BuildDemo::timerCallback() {
    const double now = juce::Time::getMillisecondCounterHiRes();
    for (int chained = 0; chained < 64; ++chained) {
        if (!inBeat_) {
            if (beats_.empty()) { stopTimer(); return; }
            current_ = std::move(beats_.front());
            beats_.pop_front();
            beatStart_ = now;
            inBeat_ = true;
            if (current_.begin) current_.begin();
            if (!isTimerRunning()) { inBeat_ = false; return; }
        }
        const double elapsed = now - beatStart_;
        if (current_.until) {
            if (!current_.until() && elapsed < kWaitMs) return;
            inBeat_ = false;
            continue;
        }
        const double length = current_.ms / speed_;
        const float t = length <= 0.0 ? 1.0f : (float) std::min(1.0, elapsed / length);
        if (current_.tick) current_.tick(t);
        if (t < 1.0f) return;
        inBeat_ = false;
    }
}

void BuildDemo::queue(double ms, std::function<void()> begin, std::function<void(float)> tick) {
    beats_.push_back({ms, std::move(begin), std::move(tick), {}});
}

void BuildDemo::queueUntil(std::function<bool()> done, double nominalMs) {
    beats_.push_back({nominalMs, {}, {}, std::move(done)});
}

void BuildDemo::queueMove(Where where, double ms) {
    auto from = std::make_shared<juce::Point<int>>();
    auto to = std::make_shared<juce::Point<int>>();
    queue(ms, [from, to, where = std::move(where)] {
              *from = pointer();
              *to = where().value_or(*from);
          },
          [this, from, to](float t) { pointTo(between(*from, *to, easeInOut(t))); });
}

void BuildDemo::queueBox(const buildscript::Step& step) {
    const auto* target = target_.byName(step.box);
    if (target == nullptr) return;
    const auto at = positions_[step.box];
    std::string existing;
    if (hasRole(target->classRaw, role::kMasterOut))
        for (const auto& c : host_.model().organisms)
            if (hasRole(c.classRaw, role::kMasterOut) && claimed_.insert(c.name).second) { existing = c.name; break; }

    if (!existing.empty()) {
        queueDrag([existing] { return existing; }, target->name, at);
    } else if (hasRole(target->classRaw, role::kMidiTrack)) {
        queueTrack(*target, TrackKind::Midi, at);
    } else if (hasRole(target->classRaw, role::kAudioTrack)) {
        queueTrack(*target, TrackKind::Audio, at);
    } else if (hasRole(target->classRaw, role::kVideoTrack)) {
        queueTrack(*target, TrackKind::Video, at);
    } else {
        queuePick(*target, at);
        const auto picked = builddemo::pickerClassFor(target->classRaw);
        if (!DrivablePicker::sameClass(picked, target->classRaw) && !builddemo::reachesBySize(picked, target->classRaw))
            queueReclass(*target);
    }
    queueParams(*target, builddemo::isOutboard(target->classRaw));
    for (auto i : step.cords) queueCord(cords_[i]);
    queue(350);
}

void BuildDemo::queueDrag(std::function<std::string()> live, const std::string& name, juce::Point<int> at) {
    auto from = std::make_shared<juce::Point<int>>();
    auto who = std::make_shared<std::string>();
    queueMove([this, live, from, who]() -> std::optional<juce::Point<int>> {
        *who = live();
        if (who->empty()) return std::nullopt;
        *from = host_.position(*who);
        return canvas_.screenPointOf(*from + kBoxGrip);
    }, 500);
    queue(200, [this, who] {
        if (who->empty()) return;
        canvas_.select(*who);
        canvas_.refresh();
    });
    queue(650, {}, [this, who, from, at](float t) {
        if (who->empty()) return;
        const auto p = between(*from, at, easeInOut(t));
        host_.setPosition(*who, p);
        pointTo(canvas_.screenPointOf(p + kBoxGrip));
        canvas_.refresh();
    });
    queue(250, [this, who, name] {
        if (who->empty()) return;
        if (*who != name) host_.renameOrganism(*who, name);
        canvas_.select(name);
        props_.openFor(name);
        canvas_.refresh();
    });
}

void BuildDemo::queueTrack(const OrganismModel& target, TrackKind kind, juce::Point<int> at) {
    const int row = kind == TrackKind::Audio ? 0 : kind == TrackKind::Midi ? 1 : 2;
    auto button = std::make_shared<std::optional<juce::Point<int>>>();
    queueMove([this, button] {
        *button = hooks_.addTrackButton ? hooks_.addTrackButton() : std::nullopt;
        return *button;
    }, 500);
    queue(450, [this] { if (hooks_.openTrackMenu) hooks_.openTrackMenu(); });
    queueMove([button, row]() -> std::optional<juce::Point<int>> {
        if (!button->has_value()) return std::nullopt;
        return **button + kMenuFirstItem + juce::Point<int>(0, juce::roundToInt(kMenuRowPx * row));
    }, 300);
    queue(250, [this, target, kind, at] {
        juce::PopupMenu::dismissAllActiveMenus();
        made_ = hooks_.makeTrack ? hooks_.makeTrack(kind) : std::string();
        if (made_.empty()) made_ = host_.addOrganism(target.classRaw, at, canvas_.scope());
    });
    queueDrag([this] { return made_; }, target.name, at);
}

}

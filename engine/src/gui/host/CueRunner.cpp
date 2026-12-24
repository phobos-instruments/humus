// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/CueRunner.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "core/cues/CueMotion.h"
#include "core/lists/ItemList.h"
#include "gui/host/BrickHost.h"
#include "gui/host/HostCore.h"
#include "hum/Organism.h"

namespace hum {

namespace {
constexpr double kSettleGap = 1e-9;
}

void CueRunner::tick(double now) {
    now_ = now;
    releasePresses();
    forgetGone();
    for (const auto& c : host_.model().organisms)
        if (auto* source = sourceOf(c.name)) {
            follow(c.name);
            take(c.name, *source);
        }
    for (auto& [director, show] : shows_) glide(show);
}

CueSource* CueRunner::sourceOf(const std::string& director) {
    return dynamic_cast<CueSource*>(host_.liveOrganism(director));
}

std::string CueRunner::listOf(const std::string& director) {
    auto* source = sourceOf(director);
    return source == nullptr ? std::string() : host_.liveParamText(director, source->cueListParam());
}

void CueRunner::follow(const std::string& director) {
    auto& show = shows_[director];
    auto ids = items::idsOf(listOf(director));
    if (show.idsKnown && ids != show.ids) {
        const auto places = items::newPlaces(show.ids, ids);
        host_.retargetParams(director, [&places](const std::string& param) {
            const int cue = cueOfAction(param);
            if (cue < 0 || cue >= (int) places.size()) return param;
            const int place = places[(std::size_t) cue];
            return place < 0 ? std::string() : cueAction(place);
        });
    }
    show.ids = std::move(ids);
    show.idsKnown = true;
}

void CueRunner::reset() {
    shows_.clear();
    pressed_.clear();
    driven_.clear();
}

void CueRunner::take(const std::string& director, CueSource& source) {
    std::array<CueSource::Event, kEventsPerTick> events{};
    const int n = source.takeCueEvents(events.data(), (int) events.size());
    for (int i = 0; i < n; ++i) {
        const auto& e = events[(std::size_t) i];
        switch (e.press) {
            case CueSource::Press::Go: go(director); break;
            case CueSource::Press::Back: back(director); break;
            case CueSource::Press::Stop: stopGlides(director); break;
            case CueSource::Press::Note: heard(director, e.note); break;
        }
    }
}

void CueRunner::heard(const std::string& director, int note) {
    auto& show = shows_[director];
    if (show.learning >= 0) {
        const int cue = show.learning;
        show.learning = -1;
        auto* source = sourceOf(director);
        if (source == nullptr) return;
        host_.pushUndo();
        host_.setParamText(director, source->cueListParam(), items::withNote(listOf(director), cue, note));
        return;
    }
    if (const int cue = items::indexWithNote(listOf(director), note); cue >= 0) fire(director, cue);
}

void CueRunner::fire(const std::string& director, int cue) {
    const auto list = listOf(director);
    const int count = (int) items::read(list).size();
    if (cue < 0 || cue >= count) return;
    auto& show = shows_[director];
    const auto commands = cues::commandsAt(list, cue);
    for (std::size_t i = 0; i < commands.size(); ++i) run(show, commands[i], cue, (int) i);
    show.next = std::min(cue + 1, count);
    show.fired = cue;
    show.firedAt = now_;
}

void CueRunner::fireCommand(const std::string& director, int cue, int command) {
    const auto commands = cues::commandsAt(listOf(director), cue);
    if (command < 0 || command >= (int) commands.size()) return;
    run(shows_[director], commands[(std::size_t) command], cue, command);
}

bool CueRunner::commandLit(const std::string& director, int cue, int command) const {
    const auto show = shows_.find(director);
    if (show == shows_.end()) return false;
    const auto ran = show->second.ran.find({cue, command});
    if (ran == show->second.ran.end()) return false;
    const auto& [target, at] = ran->second;
    return show->second.glides.gliding(target, cue) || now_ - at < kFlashSeconds;
}

void CueRunner::run(Show& show, const cues::Command& given, int cue, int index) {
    auto command = given;
    command.to = cueRange(host_.model(), command.box, command.param).clamp(command.to);
    const cues::Target target{command.box, command.param};
    show.ran[{cue, index}] = {target, now_};
    if (host_.model().byName(command.box) == nullptr || show.glides.held(target)) return;
    show.glides.stop(target);
    switch (cueMotion(host_.model(), command.box, command.param)) {
        case CueMotion::Press:
            write(target, 1.0);
            pressed_.push_back(target);
            return;
        case CueMotion::Jump:
            write(target, command.to);
            return;
        case CueMotion::Glide:
            if (command.seconds <= 0.0) { write(target, command.to); return; }
            show.glides.start(target, host_.liveParamValue(command.box, command.param), command.to,
                              command.seconds, command.curve, cue, now_);
            return;
    }
}

void CueRunner::write(const cues::Target& target, double value) {
    driven_.insert(target);
    LiveControlHold live(core_);
    host_.setParam(target.box, target.param, value);
}

void CueRunner::glide(Show& show) {
    if (show.glides.empty()) return;
    const auto reader = [this](const cues::Target& t) { return host_.liveParamValue(t.box, t.param); };
    for (const auto& w : show.glides.tick(now_, reader)) {
        write(w.target, w.value);
        const double stored = host_.liveParamValue(w.target.box, w.target.param);
        if (std::abs(stored - w.value) > kSettleGap) show.glides.settle(w.target, stored);
    }
}

void CueRunner::releasePresses() {
    auto pressed = std::move(pressed_);
    pressed_.clear();
    for (const auto& t : pressed)
        if (host_.model().byName(t.box) != nullptr) write(t, 0.0);
}

void CueRunner::forgetGone() {
    for (auto it = shows_.begin(); it != shows_.end();)
        it = host_.model().byName(it->first) == nullptr ? shows_.erase(it) : std::next(it);
    for (auto it = driven_.begin(); it != driven_.end();)
        it = host_.model().byName(it->box) == nullptr ? driven_.erase(it) : std::next(it);
}

std::string CueRunner::transportBox() { return core_.clockNodeName(); }

std::string CueRunner::metapadBox() { return core_.metapadNodeName(); }

void CueRunner::go(const std::string& director) { fire(director, nextCue(director)); }

void CueRunner::back(const std::string& director) {
    auto& show = shows_[director];
    show.next = std::max(0, show.next - 1);
}

void CueRunner::stopGlides(const std::string& director) {
    if (auto it = shows_.find(director); it != shows_.end()) it->second.glides.stopAll();
}

void CueRunner::learn(const std::string& director, int cue) { shows_[director].learning = cue; }

int CueRunner::nextCue(const std::string& director) const {
    const auto it = shows_.find(director);
    return it == shows_.end() ? 0 : it->second.next;
}

int CueRunner::learning(const std::string& director) const {
    const auto it = shows_.find(director);
    return it == shows_.end() ? -1 : it->second.learning;
}

double CueRunner::progress(const std::string& director, int cue) const {
    const auto it = shows_.find(director);
    return it == shows_.end() ? -1.0 : it->second.glides.cueProgress(cue, now_);
}

bool CueRunner::flashing(const std::string& director, int cue) const {
    const auto it = shows_.find(director);
    return it != shows_.end() && it->second.fired == cue && now_ - it->second.firedAt < kFlashSeconds;
}

void CueRunner::renameBox(const std::string& from, const std::string& to) {
    std::set<cues::Target> driven;
    for (const auto& t : driven_) driven.insert({t.box == from ? to : t.box, t.param});
    driven_ = std::move(driven);
    if (auto it = shows_.find(from); it != shows_.end()) {
        shows_[to] = std::move(it->second);
        shows_.erase(from);
    }
    for (const auto& c : host_.model().organisms) {
        auto* source = sourceOf(c.name);
        if (source == nullptr) continue;
        const auto list = listOf(c.name);
        const auto renamed = cues::renamedBox(list, from, to);
        if (renamed != list) host_.setParamText(c.name, source->cueListParam(), renamed);
    }
}

}

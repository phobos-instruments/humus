// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/BuildDemo.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "core/params/ParamSchema.h"
#include "gui/host/EngineHost.h"
#include "gui/host/ModelHost.h"
#include "gui/patcher/PatcherCanvas.h"
#include "gui/properties/PropertiesPane.h"
#include "hum/caps/Params.h"

namespace hum {

namespace {

constexpr int kKnobLift = 26;

float easeOut(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }
float easeInOut(float t) { return t < 0.5f ? 2.0f * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) / 2.0f; }

const ParamDesc* descOf(const std::vector<ParamDesc>& schema, const std::string& param) {
    for (const auto& d : schema)
        if (d.name == param) return &d;
    return nullptr;
}

bool isDefault(const Parameter& p, const ParamDesc& d) {
    return std::abs(p.value - d.def) <= 1e-9 * std::max(1.0, std::abs(d.max - d.min));
}

bool isLevel(const std::string& param) {
    const auto p = juce::String(param).toLowerCase();
    for (const char* word : {"gain", "level", "volume", "vol", "fader", "output", "pan"})
        if (p.startsWith(word)) {
            const auto rest = p.substring((int) std::strlen(word));
            if (rest.isEmpty() || rest[0] == '_' || rest[0] == ' ' || juce::CharacterFunctions::isDigit(rest[0]))
                return true;
        }
    return false;
}

}

void BuildDemo::queueReclass(const OrganismModel& target) {
    const auto name = target.name;
    const auto cls = target.classRaw;
    queueMove([this, name]() -> std::optional<juce::Point<int>> {
        if (const auto r = props_.reclassScreenBounds(name)) return r->getCentre();
        return std::nullopt;
    }, 380);
    queue(300, [this, name, cls] {
        const auto now = host_.replaceOrganism(name, cls);
        static_cast<ModelHost&>(host_).noteTopologyChanged();
        if (!now.empty() && now != name) host_.renameOrganism(now, name);
        props_.openFor(name);
        canvas_.refresh();
    });
    queue(350);
}

void BuildDemo::queueParams(const OrganismModel& target, bool outboard) {
    const auto name = target.name;
    const auto& schema = schemaFor(target.classRaw);
    std::vector<Parameter> quiet;
    std::vector<Turn> turns;
    for (const auto& p : target.properties) {
        const auto* d = descOf(schema, p.name);
        if (d == nullptr || !p.text.empty() || d->isText || p.isRange || d->isTrigger) {
            quiet.push_back(p);
            continue;
        }
        if (isDefault(p, *d)) continue;
        const Turn turn{name, p.name, d->def, p.value, !(d->isBool || d->isEnum || d->isInt)};
        if (outboard && turn.smooth && isLevel(p.name)) levels_.push_back(turn);
        else if ((int) turns.size() < kMaxKnobsShown) turns.push_back(turn);
        else quiet.push_back(p);
    }

    queue(0, [this, name, quiet] {
        EngineHost::NoLatchScope noLatch(host_);
        for (const auto& p : quiet) {
            if (!p.text.empty())  host_.setParamText(name, p.name, p.text);
            else if (p.isRange)   host_.setParamRange(name, p.name, p.rangeMin, p.rangeMax);
            else                  host_.setParam(name, p.name, p.value);
        }
        props_.reloadValuesFor(name);
    });
    for (const auto& t : turns) queueTurn(t);
}

void BuildDemo::queueTurn(const Turn& t) {
    queueMove([this, t]() -> std::optional<juce::Point<int>> {
        if (const auto r = props_.controlScreenBounds(t.organism, t.param)) return r->getCentre();
        return std::nullopt;
    }, 380);
    auto anchor = std::make_shared<juce::Point<int>>();
    auto instant = std::make_shared<bool>(false);
    queue(t.smooth ? 650 : 220,
          [this, t, anchor, instant] {
              *anchor = pointer();
              auto* reload = dynamic_cast<ReloadOnParam*>(host_.liveOrganism(t.organism));
              *instant = !t.smooth || (reload != nullptr && reload->reloadsOn(t.param));
              if (!*instant) return;
              EngineHost::NoLatchScope noLatch(host_);
              host_.setParam(t.organism, t.param, t.to);
              props_.reloadValuesFor(t.organism);
          },
          [this, t, anchor, instant](float x) {
              if (*instant) return;
              const float e = easeOut(x);
              EngineHost::NoLatchScope noLatch(host_);
              host_.setParam(t.organism, t.param, x >= 1.0f ? t.to : t.from + (t.to - t.from) * e);
              props_.reloadValuesFor(t.organism);
              const int lift = juce::roundToInt((float) kKnobLift * e) * (t.to >= t.from ? -1 : 1);
              pointTo(*anchor + juce::Point<int>(0, lift));
          });
    queue(140);
}

void BuildDemo::queueLevels() {
    std::string current;
    int shown = 0;
    for (const auto& t : levels_) {
        if (t.organism != current) {
            current = t.organism;
            shown = 0;
            queue(500, [this, name = current] {
                canvas_.select(name);
                props_.openFor(name);
                canvas_.refresh();
            });
        }
        if (shown++ < kMaxLevelsShown) {
            queueTurn(t);
            continue;
        }
        queue(0, [this, t] {
            EngineHost::NoLatchScope noLatch(host_);
            host_.setParam(t.organism, t.param, t.to);
            props_.reloadValuesFor(t.organism);
        });
    }
}

void BuildDemo::queueCord(const buildscript::Cord& cord) {
    using Kind = buildscript::CordKind;
    if (cord.kind == Kind::Control) {
        queue(0, [this, cord] { connect(cord); });
        return;
    }
    const bool midi = cord.kind == Kind::Midi, video = cord.kind == Kind::Video;
    queueMove([this, cord, midi, video] { return canvas_.portScreenPoint(cord.src, cord.outlet, true, midi, video); },
              380);
    auto from = std::make_shared<juce::Point<int>>();
    auto to = std::make_shared<std::optional<juce::Point<int>>>();
    queue(520,
          [this, cord, midi, video, from, to] {
              *from = pointer();
              *to = canvas_.portScreenPoint(cord.dst, cord.inlet, false, midi, video);
          },
          [this, cord, midi, video, from, to](float x) {
              if (!to->has_value()) return;
              const auto p = *from + ((**to - *from).toFloat() * easeInOut(x)).roundToInt();
              pointTo(p);
              canvas_.showGhostCord(cord.src, cord.outlet, midi, video, p);
          });
    queue(160, [this, cord] {
        canvas_.hideGhostCord();
        connect(cord);
    });
}

void BuildDemo::connect(const buildscript::Cord& c) {
    using Kind = buildscript::CordKind;
    switch (c.kind) {
        case Kind::Audio:   host_.connect(c.src, c.outlet, c.dst, c.inlet); break;
        case Kind::Midi:    host_.connectMidi(c.src, c.outlet, c.dst, c.inlet); break;
        case Kind::Video:   host_.connectVideo(c.src, c.outlet, c.dst, c.inlet); break;
        case Kind::Control: host_.connectControl(c.src, c.outlet, c.dst, c.inlet); break;
    }
    canvas_.refresh();
}

void BuildDemo::queueFinish() {
    queueLevels();
    queue(500, [this] {
        canvas_.select("");
        canvas_.refresh();
    });
    queue(0, [this] {
        stopTimer();
        beats_.clear();
        if (hooks_.finish) hooks_.finish();
    });
}

}

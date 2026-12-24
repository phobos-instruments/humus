// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/packs/Categories.h"
#include "core/midi/MidiControl.h"
#include "core/params/RangeEnd.h"
#include "core/params/ParamSchema.h"
#include "core/params/ParamUnit.h"
#include "gui/host/BrickHost.h"
#include "gui/editor/BankSlotSpec.h"
#include "gui/editor/ControlDefaults.h"
#include "gui/editor/DawMacroMenu.h"
#include "gui/editor/ParamRanges.h"
#include "gui/host/EngineHostAutomation.h"
#include "gui/host/EngineHostMidiControl.h"
#include "gui/editor/FollowPick.h"
#include "gui/editor/grids/StepShape.h"
#include "gui/common/Localisation.h"
#include "gui/host/ModHost.h"
#include "gui/host/NodeEvolve.h"
#include "gui/host/NodeRandomize.h"
#include "gui/host/OscHost.h"
#include "core/net/KeyAddress.h"
#include "gui/editor/KeyLearner.h"
#include "gui/editor/ParamLearners.h"
#include "gui/editor/QuickMapWindow.h"
#include "gui/editor/RangePrompt.h"
#include "hum/Swing.h"
#include "io/PatchDocument.h"

namespace hum {

inline Unit paramUnit(BrickHost& host, const std::string& organism,
                      const std::string& param) {
    if (auto* cm = host.model().byName(organism)) {
        if (isClockPseudo(cm->displayClass) && param == kTempoParam) return Unit::Bpm;
        if (isClockPseudo(cm->displayClass) && param == kGrooveParam) return Unit::Percent;
        const auto base = rangeBaseOf(param);
        for (const auto& d : schemaFor(cm->classRaw))
            if (d.name == base) return unitResolve(d.name, d.unit, d.min, d.max);
    }
    return Unit::None;
}

inline std::vector<std::string> controlTargets(BrickHost& host, const std::string& organism) {
    std::vector<std::string> out;
    const auto* cm = host.model().byName(organism);
    if (cm == nullptr) return out;
    if (isClockPseudo(cm->displayClass)) {
        out.push_back(kTempoParam);
        out.push_back(kMeterBeatsParam);
        out.push_back(kMeterUnitParam);
        out.push_back(kGrooveParam);
        out.push_back(kGrooveGridParam);
        out.push_back(kRandomAction);
        for (const char* a : {kPlayAction, kStopAction, kPlayFromStartAction,
                              kGoToStartAction, kGoToEndAction, kCaptureAction,
                              kLoopToggleAction, kPanicAction})
            out.push_back(a);
        return out;
    }
    if (isMetapadPseudo(cm->displayClass)) {
        out.push_back(kMetaXParam);
        out.push_back(kMetaYParam);
        if (!host.model().metapad.snapshots.empty()) out.push_back(kMetaRecallParam);
        out.push_back(kMetaTemperatureParam);
        out.push_back(kMetaInterpolateParam);
        out.push_back(kMetaSnapshotAction);
        return out;
    }
    for (const auto& d : schemaFor(cm->classRaw))
        if (!d.isText && d.offered()) out.push_back(d.name);
    out.push_back(kBypassParam);
    if (nodeSupportsRandom(host, organism)) out.push_back(kRandomAction);
    if (nodeSupportsEvolve(host, organism)) out.push_back(kEvolveAction);
    if (!cm->presets.empty()) {
        out.push_back(kPresetNextAction);
        out.push_back(kPresetPrevAction);
    }
    for (const auto& bank : steppedBankParams(cm->displayClass)) {
        out.push_back(stepAction(bank, 1));
        out.push_back(stepAction(bank, -1));
    }
    if (grids::stepshape::hasRow(cm->displayClass)) {
        out.push_back(stepAction(grids::stepshape::kCountTarget, 1));
        out.push_back(stepAction(grids::stepshape::kCountTarget, -1));
    }
    return out;
}

inline void clearMidiFor(BrickHost& host, const std::string& organism, const std::string& param) {
    for (const auto& name : controlNames(host, organism, param)) {
        std::vector<MidiSource> ccs;
        for (const auto& e : host.midi().map().entries())
            if (e.organism == organism && e.param == name) ccs.push_back(e.source());
        for (const auto& cc : ccs) host.midi().clearCC(cc, organism, name);
    }
}

inline void clearAddressesFor(BrickHost& host, const std::string& organism, const std::string& param,
                              bool keys) {
    for (const auto& name : controlNames(host, organism, param)) {
        std::vector<std::string> addrs;
        for (const auto& e : host.osc().map().entries())
            if (e.organism == organism && e.param == name && isKeyAddress(e.address) == keys)
                addrs.push_back(e.address);
        for (const auto& a : addrs) host.osc().clearAddress(a, organism, name);
    }
}

inline void clearOscFor(BrickHost& host, const std::string& organism, const std::string& param) {
    clearAddressesFor(host, organism, param, false);
}

inline void clearKeyFor(BrickHost& host, const std::string& organism, const std::string& param) {
    clearAddressesFor(host, organism, param, true);
}

inline void clearRoutesFor(BrickHost& host, const std::string& organism, const std::string& param,
                           int which) {
    for (const auto& name : controlNames(host, organism, param)) {
        std::vector<std::pair<std::string, std::string>> routes;
        for (const auto& e : host.mod().map().entries()) {
            if (e.organism != organism || e.param != name) continue;
            if (which >= 0 && isParamSource(e.value) != (which == 1)) continue;
            routes.push_back({e.source, e.value});
        }
        for (const auto& sv : routes) host.mod().clearRoute(sv.first, sv.second, organism, name);
    }
}

inline void clearAllControlFor(BrickHost& host, const std::string& organism,
                               const std::string& param) {
    clearRoutesFor(host, organism, param, -1);
    clearMidiFor(host, organism, param);
    clearOscFor(host, organism, param);
    host.removeDawControlTarget(organism, param);
    for (const auto& name : controlNames(host, organism, param))
        if (host.automation().isAutomated(organism, name)) host.automation().remove(organism, name);
}

inline bool anyMidiFor(BrickHost& host, const std::string& organism, const std::string& param) {
    for (const auto& name : controlNames(host, organism, param))
        for (const auto& e : host.midi().map().entries())
            if (e.organism == organism && e.param == name) return true;
    return false;
}

inline bool anyAddressFor(BrickHost& host, const std::string& organism, const std::string& param,
                          bool keys) {
    for (const auto& name : controlNames(host, organism, param))
        for (const auto& e : host.osc().map().entries())
            if (e.organism == organism && e.param == name && isKeyAddress(e.address) == keys)
                return true;
    return false;
}

inline bool anyOscFor(BrickHost& host, const std::string& organism, const std::string& param) {
    return anyAddressFor(host, organism, param, false);
}

inline bool anyKeyFor(BrickHost& host, const std::string& organism, const std::string& param) {
    return anyAddressFor(host, organism, param, true);
}

inline juce::String targetOwnerLabel(BrickHost& host, const std::string& organism) {
    const auto* cm = host.model().byName(organism);
    const auto pseudo = cm != nullptr ? pseudoOwnerLabel(cm->displayClass) : std::string();
    return pseudo.empty() ? juce::String(organism) : juce::String(pseudo);
}

class FollowPicker {
public:
    static FollowPicker& instance() { static FollowPicker p; return p; }

    std::function<void(const juce::String&)> onStatus;

    void arm(BrickHost& host, std::string organism, std::string param,
             double lo, double hi, std::function<void()> onChanged) {
        armedHost_ = &host;
        const auto target = juce::String(organism) + " / " + juce::String(param);
        if (onStatus) onStatus(tr("organism-editor.follow-click-the-control",
                                  "Follow: click the control that should move {target}", {{"target", target}}));
        window_ = std::make_unique<QuickMapWindow>(
            tr("organism-editor.follow-a-control", "Follow a Control"),
            tr("organism-editor.click-any-knob-to-make-it-move", "Click any knob to make it move\n{target}",
               {{"target", target}}),
            [] { juce::MessageManager::callAsync([] { FollowPicker::instance().cancel(); }); });
        followpick::arm([this, &host, organism, param, lo, hi, onChanged]
                        (const std::string& from, const std::string& value) {
            close();
            if (from == organism && value == param) {
                if (onStatus) onStatus(tr("organism-editor.a-control-cannot-follow-itself",
                                         "Follow: a control cannot follow itself"));
                return;
            }
            const auto src = std::string(kParamSource) + value;
            const auto title = juce::String(from) + " / " + juce::String(value)
                             + juce::String::fromUTF8(" \xe2\x86\x92 ") + juce::String(param);
            auto status = onStatus;
            if (paramIsSwitch(host, organism, param)) {
                host.mod().mapRoute(from, src, organism, param, lo, hi);
                if (status) status(tr("organism-editor.follow-route", "Follow: {route}", {{"route", title}}));
                if (onChanged) onChanged();
                return;
            }
            const auto at = juce::Desktop::getMousePosition();
            juce::MessageManager::callAsync([&host, organism, param, from, src, title,
                                             lo, hi, at, status, onChanged] {
                RangePrompt::show({at.x, at.y, 1, 1}, title, paramUnit(host, organism, param),
                                  lo, hi,
                                  [&host, organism, param, from, src, title, status,
                                   onChanged](double a, double b) {
                                      host.mod().mapRoute(from, src, organism, param, a, b);
                                      if (status) status(tr("organism-editor.follow-route", "Follow: {route}", {{"route", title}}));
                                      if (onChanged) onChanged();
                                  });
            });
        });
    }

    void cancel() {
        if (followpick::armed() && onStatus) onStatus(tr("organism-editor.follow-cancelled", "Follow cancelled"));
        close();
    }

    bool armedOn(const BrickHost& host) const { return armedHost_ == &host && followpick::armed(); }

private:
    void close() {
        followpick::cancel();
        window_.reset();
        armedHost_ = nullptr;
    }
    std::unique_ptr<QuickMapWindow> window_;
    const BrickHost* armedHost_ = nullptr;
};

void quickMapMidi(BrickHost& host, const std::string& organism, const std::string& param);
void learnMidi(BrickHost& host, const std::string& organism, const std::string& param);

inline constexpr int kAutomateMenuFirstOwnId = 1000;

inline void showAutomateMenu(BrickHost& host, const std::string& organism,
                             const std::string& param, juce::Point<int> screen,
                             std::function<void()> onChanged,
                             bool allowAutomate = true,
                             std::function<void(bool)> automateOverride = {},
                             juce::PopupMenu head = {},
                             std::function<void(int)> onHeadPick = {}) {
    const bool automated = allowAutomate && host.automation().isAutomated(organism, param);
    const auto range = paramRange(host, organism, param);
    const double lo = range.first, hi = range.second;
    const bool mapped = anyMidiFor(host, organism, param);
    const bool oscMapped = anyOscFor(host, organism, param);
    const bool keyMapped = anyKeyFor(host, organism, param);
    bool modMapped = false, followMapped = false;
    for (const auto& name : controlNames(host, organism, param))
        for (const auto& e : host.mod().map().entries()) {
            if (e.organism != organism || e.param != name) continue;
            (isParamSource(e.value) ? followMapped : modMapped) = true;
        }

    const auto sources = host.mod().availableSources();

    juce::PopupMenu m = std::move(head);
    if (m.getNumItems() > 0) m.addSeparator();
    const bool rollable = paramSupportsRandom(host, organism, param);
    const bool lockable = rollTouchesParam(host, organism, param);
    const bool locked = lockable && host.rollLocked(organism, param);
    if (paramHasDefault(host, organism, param)) {
        m.addItem(14, tr("organism-editor.reset", "Reset"));
        if (!rollable && !lockable) m.addSeparator();
    }
    if (rollable || lockable) {
        if (rollable) m.addItem(10, tr("organism-editor.random", "Random"));
        if (lockable) m.addItem(11, tr("organism-editor.exclude-from-random", "Exclude from Random"), true, locked);
        m.addSeparator();
    }
    if (allowAutomate) {
        m.addItem(1, automated ? tr("organism-editor.unautomate", "Unautomate") : tr("organism-editor.automate", "Automate"));
        m.addSeparator();
    }
    const int dawMacro = addDawMacroMenu(m, host, organism, param);
    m.addItem(3, tr("organism-editor.midi-learn", "MIDI Learn"));
    m.addItem(17, tr("organism-editor.midi-mapping", "MIDI Mapping..."));
    m.addItem(4, tr("organism-editor.clear-midi", "Clear MIDI"), mapped);
    m.addItem(15, tr("organism-editor.key-learn", "Key Learn"));
    m.addItem(16, tr("organism-editor.clear-key", "Clear Key"), keyMapped);
    if (host.osc().enabled() || oscMapped) {
        m.addSeparator();
        m.addItem(5, tr("organism-editor.osc-learn", "OSC Learn"), host.osc().enabled());
        m.addItem(6, tr("organism-editor.clear-osc", "Clear OSC"), oscMapped);
    }
    {
        juce::PopupMenu mod, follow, modNode, followNode;
        std::string modOpen, followOpen;
        bool modOpenRouted = false, followOpenRouted = false;
        auto flush = [](juce::PopupMenu& into, juce::PopupMenu& node, std::string& open,
                        bool& openRouted) {
            if (!open.empty())
                into.addSubMenu(juce::String(open), node, true, juce::Image(),
                                openRouted, 0);
            node.clear();
            open.clear();
            openRouted = false;
        };
        for (size_t i = 0; i < sources.size(); ++i) {
            const auto& [from, value] = sources[i];
            const bool isParam = isParamSource(value);
            const auto shown = paramSourceName(value);
            if (from == organism && shown == param) continue;
            auto& into = isParam ? follow : mod;
            auto& node = isParam ? followNode : modNode;
            auto& open = isParam ? followOpen : modOpen;
            auto& openRouted = isParam ? followOpenRouted : modOpenRouted;
            if (from != open) { flush(into, node, open, openRouted); open = from; }
            bool routed = false;
            for (const auto& e : host.mod().map().entries())
                if (e.organism == organism && e.param == param
                    && e.source == from && e.value == value)
                    routed = true;
            openRouted = openRouted || routed;
            node.addItem(100 + (int) i, juce::String(shown), true, routed);
        }
        flush(mod, modNode, modOpen, modOpenRouted);
        flush(follow, followNode, followOpen, followOpenRouted);
        juce::PopupMenu followTop;
        followTop.addItem(13, tr("organism-editor.pick-a-control", "Pick a control..."));
        if (follow.getNumItems() > 0) {
            followTop.addSeparator();
            followTop.addSubMenu(tr("organism-editor.from-a-list", "From a list"), follow,
                                 true, juce::Image(), followMapped, 0);
        }
        m.addSeparator();
        m.addSubMenu(tr("organism-editor.control-with", "Control with"), mod, mod.getNumItems() > 0);
        if (modMapped) m.addItem(12, tr("organism-editor.release-control", "Release control"));
        m.addSeparator();
        m.addSubMenu(tr("organism-editor.follow", "Follow"), followTop);
        if (followMapped) m.addItem(8, tr("organism-editor.stop-following", "Stop following"));
    }
    m.addSeparator();
    m.addItem(9, tr("organism-editor.clear-all-control", "Clear all control"),
              automated || mapped || oscMapped || keyMapped || modMapped || followMapped || dawMacro >= 0);
    if (host.canShowParameterControl()) {
        m.addSeparator();
        m.addItem(7, tr("organism-editor.parameter-control", "Parameter Control..."));
    }
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({screen.x, screen.y, 1, 1}),
                    [&host, organism, param, automated, locked, lo, hi, onChanged, sources, dawMacro,
                     automateOverride, screen, onHeadPick](int r) {
        if (r >= kAutomateMenuFirstOwnId) {
            if (onHeadPick) onHeadPick(r);
            return;
        }
        if (pickDawMacro(host, organism, param, dawMacro, r, screen, lo, hi, paramUnit(host, organism, param))) {
            if (onChanged) onChanged();
            return;
        }
        if (r == 1) {
            if (automateOverride)   automateOverride(!automated);
            else if (automated)     host.automation().remove(organism, param);
            else                    host.automation().add(organism, param);
            if (onChanged) onChanged();
        } else if (r == 14) {
            resetParam(host, organism, param);
        } else if (r == 10) {
            randomizeParam(host, organism, param);
            if (onChanged) onChanged();
        } else if (r == 11) {
            host.setRollLocked(organism, param, !locked);
            if (onChanged) onChanged();
        } else if (r == 3) {
            learnMidi(host, organism, param);
        } else if (r == 17) {
            quickMapMidi(host, organism, param);
        } else if (r == 4) {
            clearMidiFor(host, organism, param);
        } else if (r == 15) {
            KeyLearner::instance().arm(host, organism, param, lo, hi);
        } else if (r == 16) {
            clearKeyFor(host, organism, param);
            if (onChanged) onChanged();
        } else if (r == 5) {
            OscLearner::instance().arm(host, organism, param, lo, hi);
        } else if (r == 6) {
            clearOscFor(host, organism, param);
        } else if (r == 13) {
            juce::MessageManager::callAsync([&host, organism, param, lo, hi, onChanged] {
                FollowPicker::instance().arm(host, organism, param, lo, hi, onChanged);
            });
        } else if (r == 7) {
            host.showParameterControl(organism, param);
        } else if (r == 8 || r == 12 || r == 9) {
            if (r == 9) clearAllControlFor(host, organism, param);
            else        clearRoutesFor(host, organism, param, r == 8 ? 1 : 0);
            if (onChanged) onChanged();
        } else if (r >= 100 && r < 100 + (int) sources.size()) {
            const auto& sv = sources[(size_t) (r - 100)];
            bool routed = false;
            for (const auto& e : host.mod().map().entries())
                if (e.organism == organism && e.param == param
                    && e.source == sv.first && e.value == sv.second)
                    routed = true;
            if (routed) {
                host.mod().clearRoute(sv.first, sv.second, organism, param);
                if (onChanged) onChanged();
            } else if (paramIsSwitch(host, organism, param)) {
                host.mod().mapRoute(sv.first, sv.second, organism, param, lo, hi);
                if (onChanged) onChanged();
            } else {
                const juce::Rectangle<int> at(screen.x, screen.y, 1, 1);
                const auto u = paramUnit(host, organism, param);
                const auto title = juce::String(sv.first) + " -> " + param;
                juce::MessageManager::callAsync([&host, at, title, u, lo, hi, organism,
                                                 param, sv, onChanged] {
                    RangePrompt::show(at, title, u, lo, hi,
                                      [&host, organism, param, sv, onChanged](double a, double b) {
                                          host.mod().mapRoute(sv.first, sv.second, organism,
                                                              param, a, b);
                                          if (onChanged) onChanged();
                                      });
                });
            }
        }
    });
}

}

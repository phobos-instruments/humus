// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <map>
#include <memory>
#include <set>
#include <cstring>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "hum/Meter.h"
#include "hum/Parameter.h"
#include "hum/Meter.h"
#include "hum/Pattern.h"
#include "hum/Transport.h"
#include "core/annotations/Annotation.h"
#include "core/cords/CordShape.h"
#include "core/net/ControlShape.h"
#include "core/params/RollScope.h"
#include "io/SharedString.h"

namespace hum::xml { class Element; }

namespace hum {

inline constexpr const char* kPatchRootTag = "humus-document";

inline bool isPatchRootTag(const std::string& tag) {
    static const std::string kSuffix = "-document";
    if (tag == "document") return true;
    return tag.size() > kSuffix.size() &&
           tag.compare(tag.size() - kSuffix.size(), kSuffix.size(), kSuffix) == 0;
}

struct PresetModel {
    int number = 0;
    std::string name;
    std::vector<Parameter> properties;
    Pattern pattern;
};

struct AutomationBreakpoint {
    double beat = 0.0;
    double value = 0.0;
    double valueMax = 0.0;
    double curve = 0.0;
    bool release = false;
};

struct AutomationLane {
    std::string propertyName;
    int propertyIndex = -1;
    std::string kind = "double";
    bool mute = false;
    bool record = false;
    std::vector<AutomationBreakpoint> points;
};

struct MidiControllerSource {
    std::string propertyName;
    int propertyIndex = -1;
    int cc = 0;
    std::vector<int> held;
    int port = 0;
    int legacyChannel = 0;
    int channel = 0;
    std::string device;
    double mapMin = 0.0;
    double mapMax = 1.0;
    ControlShape shape;
};

struct OscControllerSource {
    std::string propertyName;
    int propertyIndex = -1;
    std::string address;
    double mapMin = 0.0;
    double mapMax = 1.0;
    ControlShape shape;
};

struct ModControllerSource {
    std::string propertyName;
    int propertyIndex = -1;
    std::string sourceOrganism;
    std::string sourceValue;
    double mapMin = 0.0;
    double mapMax = 1.0;
    ControlShape shape;
    CordShape cord;
};

struct OrganismModel {
    std::string name;
    std::string classRaw;
    std::string displayClass;
    std::string kind;
    std::vector<Parameter> properties;
    bool hasBlob = false;
    SharedString pluginState;
    std::vector<PresetModel> presets;
    int currentPreset = 0;
    bool presetDirty = false;
    std::vector<AutomationLane> automation;
    std::vector<MidiControllerSource> midiSources;
    std::vector<OscControllerSource> oscSources;
    std::vector<ModControllerSource> modSources;
    Pattern pattern;
    bool internal = false;
    enum MidiReceive { kMidiOmni = 0, kMidiCordsOnly = 1, kMidiChannel = 2 };
    int midiReceiveMode = kMidiCordsOnly;
    int midiReceiveChannel = 1;
    int midiReceivePort = 0;
    enum TrackInput { kTrackInputAuto = -1, kTrackInputAll = -2, kTrackInputNone = -3 };
    int trackInput = kTrackInputAuto;
    int trackInputChannel = 0;
    int timelineRow = -1;
    std::set<std::string> rollLocked;
    std::map<std::string, std::string> rangeModes;

    std::string currentPresetName;
    std::string currentPresetSource;
};

inline void ensurePatternProperty(OrganismModel& c) {
    for (const auto& p : c.properties)
        if (p.name == "Pattern") return;
    Parameter p;
    p.name = "Pattern";
    p.type = "pattern";
    p.userEdited = true;
    c.properties.push_back(p);
}

inline constexpr const char* kBypassParam = "Bypass";

inline constexpr const char* kTrackMuteParam = "TrackMute";

inline constexpr const char* kSoloParam = "Solo";
inline constexpr const char* kArmParam = "Arm";
inline constexpr const char* kAutomationOffParam = "Automation Off";

inline constexpr const char* kRandomAction = "Random";
inline constexpr const char* kEvolveAction = "Evolve";

inline constexpr const char* kPresetNextAction = "Preset Next";
inline constexpr const char* kPresetPrevAction = "Preset Prev";

inline bool isPresetStepAction(const std::string& param) {
    return param == kPresetNextAction || param == kPresetPrevAction;
}

inline constexpr std::string_view kStepNextSuffix = " Next";
inline constexpr std::string_view kStepPrevSuffix = " Prev";

inline std::string stepAction(const std::string& param, int direction) {
    return param + std::string(direction > 0 ? kStepNextSuffix : kStepPrevSuffix);
}

inline int stepDirectionOf(const std::string& action) {
    auto endsWith = [&action](std::string_view suffix) {
        return action.size() > suffix.size()
               && std::string_view(action).substr(action.size() - suffix.size()) == suffix;
    };
    return endsWith(kStepNextSuffix) ? 1 : endsWith(kStepPrevSuffix) ? -1 : 0;
}

inline std::string stepBaseOf(const std::string& action) {
    const int direction = stepDirectionOf(action);
    if (direction == 0) return action;
    const auto suffix = direction > 0 ? kStepNextSuffix : kStepPrevSuffix;
    return action.substr(0, action.size() - suffix.size());
}

inline bool isBankStepAction(const std::string& param) {
    return stepDirectionOf(param) != 0 && !isPresetStepAction(param);
}

inline constexpr std::string_view kCueActionPrefix = "Play Cue ";
inline constexpr std::size_t kCueActionDigits = 3;
inline constexpr int kDecimalBase = 10;

inline std::string cueAction(int cue) {
    return std::string(kCueActionPrefix) + std::to_string(cue + 1);
}

inline int cueOfAction(const std::string& param) {
    const std::string_view text(param);
    if (text.size() <= kCueActionPrefix.size() || text.substr(0, kCueActionPrefix.size()) != kCueActionPrefix)
        return -1;
    const auto digits = text.substr(kCueActionPrefix.size());
    if (digits.size() > kCueActionDigits || digits.front() == '0') return -1;
    int number = 0;
    for (const char c : digits) {
        if (c < '0' || c > '9') return -1;
        number = number * kDecimalBase + (c - '0');
    }
    return number - 1;
}

inline bool isCueAction(const std::string& param) { return cueOfAction(param) >= 0; }

inline constexpr const char* kPlayAction = "Play";
inline constexpr const char* kStopAction = "Stop";
inline constexpr const char* kPlayFromStartAction = "Play From Start";
inline constexpr const char* kGoToStartAction = "Go To Start";
inline constexpr const char* kGoToEndAction = "Go To End";
inline constexpr const char* kCaptureAction = "Record";
inline constexpr const char* kLoopToggleAction = "Loop";
inline constexpr const char* kPanicAction = "Panic";

inline constexpr int kMarkers = 8;
inline constexpr const char* kMarkerActionPrefix = "Marker ";
inline constexpr const char* kMarkerBeatPrefix = "Marker At ";
inline constexpr const char* kMarkerNextAction = "Marker Next";
inline constexpr const char* kMarkerPrevAction = "Marker Prev";

inline std::string markerAction(int slot) {
    return std::string(kMarkerActionPrefix) + std::to_string(slot);
}
inline std::string markerBeatParam(int slot) {
    return std::string(kMarkerBeatPrefix) + std::to_string(slot);
}
inline int markerOfAction(const std::string& param) {
    const std::size_t n = std::strlen(kMarkerActionPrefix);
    if (param.compare(0, n, kMarkerActionPrefix) != 0) return 0;
    const auto tail = param.substr(n);
    if (tail.empty() || tail.find_first_not_of("0123456789") != std::string::npos) return 0;
    const int slot = std::atoi(tail.c_str());
    return slot >= 1 && slot <= kMarkers ? slot : 0;
}
inline bool isMarkerStepAction(const std::string& param) {
    return param == kMarkerNextAction || param == kMarkerPrevAction;
}

inline bool isTransportAction(const std::string& param) {
    return param == kPlayAction || param == kStopAction
           || param == kPlayFromStartAction || param == kGoToStartAction
           || param == kGoToEndAction || param == kCaptureAction
           || param == kLoopToggleAction || param == kPanicAction;
}

inline bool isClockPseudo(const std::string& displayClass) {
    return displayClass == "ClockPseudoSP";
}

inline constexpr const char* kTempoParam = "Tempo";
inline constexpr double kTempoMin = kMinTempoBpm;
inline constexpr double kTempoMax = kMaxTempoBpm;
inline constexpr double kTempoLaneMin = kTempoMin;
inline constexpr const char* kMeterBeatsParam = "Meter beats";
inline constexpr const char* kMeterUnitParam = "Meter unit";
inline constexpr double kMeterLaneMin = 1.0;
inline constexpr double kMeterLaneMax = 32.0;
inline bool isMeterParam(const std::string& param) {
    return param == kMeterBeatsParam || param == kMeterUnitParam;
}
inline constexpr double kTempoLaneMax = 300.0;
inline constexpr const char* kGrooveParam = "Groove";
inline constexpr const char* kGrooveGridParam = "Groove grid";
inline bool isGrooveParam(const std::string& param) {
    return param == kGrooveParam || param == kGrooveGridParam;
}
inline bool isHeldClockParam(const std::string& param) {
    return isMeterParam(param) || param == kGrooveGridParam;
}

inline bool isMetapadPseudo(const std::string& displayClass) {
    return displayClass == "MetasurfacePseudoSP";
}
inline constexpr const char* kMetaXParam = "X";
inline constexpr const char* kMetaYParam = "Y";
inline constexpr const char* kMetaInterpolateParam = "Interpolate";
inline constexpr const char* kMetaSnapshotAction = "Snapshot";
inline constexpr const char* kMetaRecallParam = "Recall";
inline constexpr const char* kMetaTemperatureParam = "Temperature";
inline constexpr double kMetaTemperatureMax = 2.0;
inline bool isMetapadAction(const std::string& param) {
    return param == kMetaInterpolateParam || param == kMetaSnapshotAction;
}

inline bool isHostSwitchTarget(const std::string& param) {
    return param == kBypassParam || param == kTrackMuteParam
        || param == kSoloParam || param == kArmParam || param == kAutomationOffParam
        || param == kRandomAction || param == kEvolveAction || rollscope::isPodAction(param) || isPresetStepAction(param)
        || isBankStepAction(param) || isCueAction(param) || isTransportAction(param);
}

inline bool modelBypassed(const OrganismModel& cm) {
    for (const auto& p : cm.properties)
        if (p.name == kBypassParam) return p.value >= 0.5;
    return false;
}

inline bool laneDrives(const OrganismModel& cm, const std::string& param) {
    for (const auto& lane : cm.automation)
        if (lane.propertyName == param && !lane.mute && !lane.points.empty()) return true;
    return false;
}

inline bool modelTrackMuted(const OrganismModel& cm) {
    for (const auto& p : cm.properties)
        if (p.name == kTrackMuteParam) return p.value >= 0.5;
    return false;
}

inline std::vector<Parameter> settingsOnly(const std::vector<Parameter>& props) {
    std::vector<Parameter> out;
    out.reserve(props.size());
    for (const auto& p : props)
        if (p.name != kBypassParam && p.name != kTrackMuteParam && p.type != "pattern") out.push_back(p);
    return out;
}

struct ConnectionModel {
    std::string src;
    int srcOutlet = 0;
    std::string dst;
    int dstInlet = 0;
    int midiChannel = 0;
    CordShape shape;
};

struct PerformanceBox {
    std::string organism;
    double startBeat = 0.0;
    double endBeat = 0.0;
};

struct ClockModel {
    double tempo = 120.0;
    double loopStart = 0.0;
    double loopEnd = 0.0;
    bool loopEnabled = false;
    std::string timeSignature;
    double songLength = 0.0;
};

inline int timeSigNumeratorOf(const std::string& payload) {
    if (payload.empty()) return 4;
    std::string row = payload.substr(0, payload.find('\n'));
    std::string field;
    if (const auto slash = row.find('/'); slash != std::string::npos) {
        field = row.substr(0, slash);
    } else {
        const auto a = row.find('\t');
        if (a == std::string::npos) return 4;
        const auto b = row.find('\t', a + 1);
        field = row.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
    }
    int total = 0;
    std::string term;
    for (size_t i = 0; i <= field.size(); ++i) {
        if (i == field.size() || field[i] == '+') {
            const int v = std::atoi(term.c_str());
            if (v > 0) total += v;
            term.clear();
        } else if (!std::isspace((unsigned char) field[i])) {
            term += field[i];
        }
    }
    return total > 0 ? total : 4;
}

inline int timeSigDenominatorOf(const std::string& payload) {
    if (payload.empty()) return 4;
    const std::string row = payload.substr(0, payload.find('\n'));
    std::string field;
    if (const auto slash = row.find('/'); slash != std::string::npos) {
        field = row.substr(slash + 1);
    } else {
        const auto bar = row.find('|');
        if (bar == std::string::npos) return 4;
        field = row.substr(bar + 1);
    }
    const int v = std::atoi(field.c_str());
    return meterUnitValid(v) ? v : 4;
}

inline Meter meterOf(const std::string& payload) {
    return Meter{timeSigNumeratorOf(payload), timeSigDenominatorOf(payload)};
}

inline std::string makeTimeSignature(int numerator, int denominator) {
    return "0\t" + std::to_string(numerator) + "\t|\t" + std::to_string(denominator);
}

struct OrganismView {
    std::string organismName;
    int patcherX = 0;
    int patcherY = 0;
    bool hasEditor = false;
    bool editorVisible = false;
    int editorX = 0;
    int editorY = 0;
    int editorMode = -1;
    int editorW = 0;
    int editorH = 0;
    int editorHalf = -1;
    bool editorCollapsed = false;
    bool editorFloating = false;
    int floatX = 0, floatY = 0, floatW = 0, floatH = 0;
    bool hasFreeSpot = false;
    int freeX = 0, freeY = 0;
};

struct AutomationView {
    std::string organismName;
    std::string propertyName;
    int propertyIndex = -1;
    int index = 0;
    int height = 50;
    bool snapTo = false;
};

struct SnapshotValue {
    int propertyIndex = -1;
    std::string type = "double";
    double value = 0.0;
    double value2 = 0.0;
};
struct SnapshotOrganism {
    std::string organismName;
    std::vector<SnapshotValue> values;
};
struct SnapshotPattern {
    std::string organismName;
    Pattern pattern;
};

struct DocumentSnapshot {
    int index = 0;
    std::string name;
    std::string colour;
    std::vector<SnapshotOrganism> organisms;
    std::vector<SnapshotPattern> patterns;
};
struct MetapadPoint {
    int snapshotIndex = 0;
    double x = 0.0, y = 0.0;
};
struct MetapadMaskEntry {
    std::string organismName;
    int propertyIndex = -1;
    bool restore = true;
};
struct MorphPathPoint { double beat = 0.0, x = 0.5, y = 0.5; };

struct MetapadModel {
    bool present = false;
    std::vector<DocumentSnapshot> snapshots;
    std::vector<MetapadPoint> points;
    std::vector<MetapadMaskEntry> mask;
    int interpolateMode = 0;
    double temperature = 1.0;
    std::vector<MorphPathPoint> morphPath;
};

struct MidiModifierModel {
    int source = -1;
    bool latching = false;
    bool ownAction = false;
};

struct PatcherViewModel {
    double zoom = 1.0;
    int left = 0;
    int top = 0;
};

struct PatchDocumentModel {
    static constexpr int kFormatVersion = 1;
    std::string version;
    bool newerFormat = false;
    std::vector<std::string> migrationNotes;
    std::vector<MidiModifierModel> midiModifiers;
    std::string applicationPath;
    std::string documentPath;
    ClockModel clock;
    std::vector<OrganismModel> organisms;
    std::vector<ConnectionModel> connections;
    std::vector<ConnectionModel> midiConnections;
    std::vector<ConnectionModel> videoConnections;
    std::vector<OrganismView> views;
    std::vector<AutomationView> automationViews;
    std::vector<PerformanceBox> perfBoxes;
    std::vector<AnnotationModel> annotations;
    MetapadModel metapad;
    std::string notes;
    PatcherViewModel patcherView;

    double masterLevel = 1.0;
    bool masterLimiter = false;
    double groove = 0.0;
    std::string grooveUnit = "1/16";
    std::map<std::string, std::string> editedAudio;
    std::map<std::string, int> audioRevisions;

    const OrganismModel* byName(const std::string& n) const {
        for (auto& c : organisms)
            if (c.name == n) return &c;
        return nullptr;
    }
    OrganismModel* byName(const std::string& n) {
        for (auto& c : organisms)
            if (c.name == n) return &c;
        return nullptr;
    }
};

inline double markerBeatIn(const PatchDocumentModel& model, int slot) {
    if (slot < 1 || slot > kMarkers) return -1.0;
    const auto name = markerBeatParam(slot);
    for (const auto& cm : model.organisms) {
        if (!isClockPseudo(cm.displayClass)) continue;
        for (const auto& p : cm.properties)
            if (p.name == name) return p.value;
    }
    return -1.0;
}

bool parsePatchTextBeside(const std::string& text, const std::string& folder, PatchDocumentModel& out,
                          std::string& error, std::unique_ptr<xml::Element>* rawOut = nullptr);
bool parsePatchFile(const std::string& path, PatchDocumentModel& out, std::string& error,
                  std::unique_ptr<xml::Element>* rawOut = nullptr);
bool parsePatchText(const std::string& xmlText, PatchDocumentModel& out, std::string& error,
                  std::unique_ptr<xml::Element>* rawOut = nullptr);

}

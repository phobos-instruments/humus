// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "io/DocumentChanges.h"

#include <cstddef>
#include <map>
#include <string>
#include <tuple>
#include <vector>

namespace hum::docchanges {

namespace {

constexpr std::size_t kNamesShown = 4;

std::string listed(const std::vector<std::string>& names) {
    std::string out;
    for (std::size_t i = 0; i < names.size() && i < kNamesShown; ++i)
        out += (i == 0 ? "" : ", ") + names[i];
    if (names.size() > kNamesShown) out += " and " + std::to_string(names.size() - kNamesShown) + " more";
    return out;
}

std::string counted(std::size_t n, const std::string& one, const std::string& many) {
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

bool sameParam(const Parameter& a, const Parameter& b) {
    return a.value == b.value && a.text == b.text && a.rangeMin == b.rangeMin && a.rangeMax == b.rangeMax;
}

bool samePoint(const AutomationBreakpoint& a, const AutomationBreakpoint& b) {
    return a.beat == b.beat && a.value == b.value && a.valueMax == b.valueMax && a.curve == b.curve
           && a.release == b.release;
}

bool sameLane(const AutomationLane& a, const AutomationLane& b) {
    if (a.propertyName != b.propertyName || a.mute != b.mute || a.points.size() != b.points.size()) return false;
    for (std::size_t i = 0; i < a.points.size(); ++i)
        if (!samePoint(a.points[i], b.points[i])) return false;
    return true;
}

bool sameSignatures(const std::vector<PatternTimeSig>& a, const std::vector<PatternTimeSig>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (a[i].tick != b[i].tick || a[i].numerator != b[i].numerator || a[i].denominator != b[i].denominator)
            return false;
    return true;
}

bool sameChannel(const PatternChannel& a, const PatternChannel& b) {
    return a.type == b.type && a.triggers == b.triggers && sameSignatures(a.timeSignatures, b.timeSignatures)
           && a.snap == b.snap && a.swing == b.swing && a.matrix == b.matrix && a.startTick == b.startTick
           && a.lengthTicks == b.lengthTicks && a.loopClip == b.loopClip && a.name == b.name && a.color == b.color
           && a.audioFile == b.audioFile && a.audioOffset == b.audioOffset && a.audioGain == b.audioGain
           && a.id == b.id && a.sourceBpm == b.sourceBpm && a.warpMode == b.warpMode
           && a.fadeInTicks == b.fadeInTicks && a.fadeOutTicks == b.fadeOutTicks && a.fadeInCurve == b.fadeInCurve
           && a.fadeOutCurve == b.fadeOutCurve && a.audioReverse == b.audioReverse && a.audioPitch == b.audioPitch;
}

template <typename T, typename Same>
bool sameList(const std::vector<T>& a, const std::vector<T>& b, Same same) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (!same(a[i], b[i])) return false;
    return true;
}

bool sameModulation(const ModControllerSource& a, const ModControllerSource& b) {
    return a.propertyName == b.propertyName && a.sourceOrganism == b.sourceOrganism && a.sourceValue == b.sourceValue
           && a.mapMin == b.mapMin && a.mapMax == b.mapMax;
}

bool samePattern(const Pattern& a, const Pattern& b) {
    return a.present == b.present && a.duration == b.duration && a.matrixResolution == b.matrixResolution
           && sameList(a.channels, b.channels, sameChannel);
}

std::map<std::string, const OrganismModel*> byName(const PatchDocumentModel& doc) {
    std::map<std::string, const OrganismModel*> out;
    for (const auto& o : doc.organisms) out[o.name] = &o;
    return out;
}

using CordKey = std::tuple<int, std::string, int, std::string, int, int>;

std::map<CordKey, int> cordsOf(const PatchDocumentModel& doc) {
    std::map<CordKey, int> out;
    int kind = 0;
    for (const auto* list : {&doc.connections, &doc.midiConnections, &doc.videoConnections}) {
        for (const auto& c : *list) ++out[{kind, c.src, c.srcOutlet, c.dst, c.dstInlet, c.midiChannel}];
        ++kind;
    }
    return out;
}

std::size_t surplus(const std::map<CordKey, int>& from, const std::map<CordKey, int>& than) {
    std::size_t n = 0;
    for (const auto& [key, count] : from) {
        const auto it = than.find(key);
        const int other = it == than.end() ? 0 : it->second;
        if (count > other) n += (std::size_t) (count - other);
    }
    return n;
}

std::size_t reshapedCords(const PatchDocumentModel& before, const PatchDocumentModel& after) {
    std::map<CordKey, CordShape> was;
    std::size_t n = 0;
    auto each = [](const PatchDocumentModel& doc, auto&& visit) {
        int kind = 0;
        for (const auto* list : {&doc.connections, &doc.midiConnections, &doc.videoConnections}) {
            for (const auto& c : *list) visit(CordKey{kind, c.src, c.srcOutlet, c.dst, c.dstInlet, c.midiChannel}, c.shape);
            ++kind;
        }
        for (const auto& o : doc.organisms)
            for (const auto& s : o.modSources)
                visit(CordKey{kind, s.sourceOrganism + '\n' + s.sourceValue, 0, o.name + '\n' + s.propertyName, 0, 0}, s.cord);
    };
    each(before, [&](const CordKey& key, const CordShape& shape) { was[key] = shape; });
    each(after, [&](const CordKey& key, const CordShape& shape) {
        const auto it = was.find(key);
        if (it != was.end() && !(it->second == shape)) ++n;
    });
    return n;
}

struct BoxChanges {
    std::vector<std::string> added, removed, reclassed, params, lanes, clips, modulation;
};

void compareParams(const OrganismModel& a, const OrganismModel& b, std::vector<std::string>& out) {
    std::map<std::string, const Parameter*> was;
    for (const auto& p : a.properties) was[p.name] = &p;
    for (const auto& p : b.properties) {
        const auto it = was.find(p.name);
        if (it != was.end() && !sameParam(*it->second, p)) out.push_back(b.name + " " + p.name);
    }
}

BoxChanges compareBoxes(const PatchDocumentModel& before, const PatchDocumentModel& after) {
    BoxChanges c;
    const auto was = byName(before);
    const auto now = byName(after);
    for (const auto& [name, box] : now)
        if (was.count(name) == 0) c.added.push_back(name);
    for (const auto& [name, box] : was) {
        const auto it = now.find(name);
        if (it == now.end()) {
            c.removed.push_back(name);
            continue;
        }
        const auto& a = *box;
        const auto& b = *it->second;
        if (a.classRaw != b.classRaw) {
            c.reclassed.push_back(name + " to " + (b.displayClass.empty() ? b.classRaw : b.displayClass));
            continue;
        }
        compareParams(a, b, c.params);
        if (!sameList(a.automation, b.automation, sameLane)) c.lanes.push_back(name);
        if (!samePattern(a.pattern, b.pattern)) c.clips.push_back(name);
        if (!sameList(a.modSources, b.modSources, sameModulation)) c.modulation.push_back(name);
    }
    return c;
}

std::size_t movedCount(const Places& before, const Places& after) {
    std::size_t n = 0;
    for (const auto& [name, at] : after) {
        const auto it = before.find(name);
        if (it != before.end() && it->second != at) ++n;
    }
    return n;
}

std::size_t annotationChanges(const PatchDocumentModel& before, const PatchDocumentModel& after) {
    std::map<std::string, const AnnotationModel*> was;
    for (const auto& a : before.annotations) was[a.id] = &a;
    std::size_t n = 0;
    for (const auto& a : after.annotations) {
        const auto it = was.find(a.id);
        if (it == was.end() || !(*it->second == a)) ++n;
        if (it != was.end()) was.erase(it);
    }
    return n + was.size();
}

}

std::vector<std::string> describe(const PatchDocumentModel& before, const PatchDocumentModel& after,
                                  const Places& placedBefore, const Places& placedAfter) {
    std::vector<std::string> out;
    const auto boxes = compareBoxes(before, after);
    if (!boxes.added.empty()) out.push_back("added " + listed(boxes.added));
    if (!boxes.removed.empty()) out.push_back("removed " + listed(boxes.removed));
    if (!boxes.reclassed.empty()) out.push_back("changed the class of " + listed(boxes.reclassed));

    const auto cordsBefore = cordsOf(before), cordsAfter = cordsOf(after);
    if (const auto n = surplus(cordsAfter, cordsBefore); n > 0) out.push_back("added " + counted(n, "cord", "cords"));
    if (const auto n = surplus(cordsBefore, cordsAfter); n > 0) out.push_back("removed " + counted(n, "cord", "cords"));
    if (const auto n = reshapedCords(before, after); n > 0)
        out.push_back("reshaped " + counted(n, "cord", "cords") + " on the canvas");

    if (!boxes.params.empty()) out.push_back("changed " + listed(boxes.params));
    if (!boxes.lanes.empty()) out.push_back("changed the automation on " + listed(boxes.lanes));
    if (!boxes.clips.empty()) out.push_back("changed the clips or steps on " + listed(boxes.clips));
    if (!boxes.modulation.empty()) out.push_back("changed the control cords into " + listed(boxes.modulation));
    if (const auto n = movedCount(placedBefore, placedAfter); n > 0)
        out.push_back("moved " + counted(n, "box", "boxes") + " on the canvas");
    if (const auto n = annotationChanges(before, after); n > 0)
        out.push_back("changed " + counted(n, "canvas note or picture", "canvas notes or pictures"));
    return out;
}

}

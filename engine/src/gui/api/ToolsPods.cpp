// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/graph/PodModel.h"
#include "gui/api/ToolInput.h"

namespace hum {

namespace {

juce::var namesOf(const std::vector<std::string>& names) {
    juce::Array<juce::var> list;
    for (const auto& n : names) list.add(juce::String(n));
    return list;
}

bool taken(const PatchDocumentModel& m, const std::string& name) {
    return m.byName(name) != nullptr || pods::isPod(m, name);
}

std::string inside(const std::string& scope, const std::string& leaf) {
    return scope.empty() ? leaf : scope + pods::kSep + leaf;
}

}

juce::String ToolRunner::makePodTool(const juce::var& in) {
    const auto* asked = in["names"].getArray();
    if (asked == nullptr || asked->isEmpty())
        return toolinput::wrong("names", "must list the boxes to group, such as [\"Kick\", \"Snare\"]");
    std::vector<std::string> members;
    for (const auto& n : *asked) {
        const auto name = n.toString().toStdString();
        if (!taken(host_.model(), name)) return unknownNode(n);
        if (std::find(members.begin(), members.end(), name) == members.end()) members.push_back(name);
    }
    const auto scope = pods::parentOf(members.front());
    for (const auto& n : members)
        if (pods::parentOf(n) != scope)
            return "error: '" + juce::String(members.front()) + "' and '" + juce::String(n)
                   + "' are on different canvases; a pod groups boxes that sit beside each other";
    const auto wanted = toolinput::text(in, "name");
    if (wanted.find(pods::kSep) != std::string::npos) return toolinput::wrong("name", "is one name, without '/'");
    if (!wanted.empty() && taken(host_.model(), inside(scope, wanted)))
        return "error: '" + juce::String(inside(scope, wanted)) + "' is taken; choose another name";

    auto at = host_.position(members.front());
    for (const auto& n : members) {
        const auto p = host_.position(n);
        at = {std::min(at.x, p.x), std::min(at.y, p.y)};
    }
    host_.beginTransaction();
    auto pod = host_.makePod(members, at, scope);
    if (!pod.empty() && !wanted.empty() && host_.renamePod(pod, wanted)) pod = inside(scope, wanted);
    host_.endTransaction();
    if (pod.empty()) return "error: could not make a pod of those boxes";
    edited_ = true;

    std::vector<std::string> boxes;
    for (const auto& n : members) boxes.push_back(inside(pod, pods::leafOf(n)));
    return toolinput::jsonText(toolinput::object({{"pod", juce::String(pod)},
                                                  {"boxes", namesOf(boxes)},
                                                  {"inlets", namesOf(pods::inlets(host_.model(), pod))},
                                                  {"outlets", namesOf(pods::outlets(host_.model(), pod))}}));
}

juce::String ToolRunner::ungroupPodTool(const juce::var& in) {
    const auto pod = toolinput::text(in, "name");
    if (!pods::isPod(host_.model(), pod)) return unknownPod(pod);
    const auto scope = pods::parentOf(pod);
    std::set<std::string> before;
    for (const auto& c : host_.model().organisms) before.insert(c.name);
    host_.ungroupPod(pod);
    edited_ = true;

    std::vector<std::string> boxes;
    for (const auto& c : host_.model().organisms) {
        if (before.count(c.name) != 0) continue;
        const auto direct = pods::inScope(c.name, scope) ? c.name : pods::childPodOf(c.name, scope);
        if (!direct.empty() && std::find(boxes.begin(), boxes.end(), direct) == boxes.end()) boxes.push_back(direct);
    }
    return toolinput::jsonText(toolinput::object({{"boxes", namesOf(boxes)}}));
}

juce::String ToolRunner::renamePod(const std::string& pod, const std::string& newName) {
    const auto scope = pods::parentOf(pod);
    const bool oneWord = newName.find(pods::kSep) == std::string::npos;
    if (!oneWord && pods::parentOf(newName) != scope)
        return "error: a pod keeps its canvas when renamed; give the new name as one word or as '"
               + juce::String(inside(scope, "Name")) + "'";
    const auto leaf = pods::leafOf(newName);
    if (leaf.empty()) return toolinput::wrong("new_name", "is empty");
    const auto target = inside(scope, leaf);
    if (target != pod && taken(host_.model(), target))
        return "error: '" + juce::String(target) + "' is taken; choose another name";
    if (!host_.renamePod(pod, leaf)) return "error: could not rename the pod";
    edited_ = true;
    return "renamed; its boxes' names now start with '" + juce::String(target) + "/'";
}

juce::String ToolRunner::removePod(const std::string& pod) {
    const auto prefix = pod + pods::kSep;
    int boxes = 0;
    for (const auto& c : host_.model().organisms)
        if (c.name.rfind(prefix, 0) == 0 && !pods::isInletClass(c.displayClass) && !pods::isOutletClass(c.displayClass))
            ++boxes;
    host_.deletePod(pod);
    edited_ = true;
    return "removed the pod and the " + juce::String(boxes) + (boxes == 1 ? " box" : " boxes") + " inside it";
}

}

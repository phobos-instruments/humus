// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/api/SchemaCheck.h"
#include "core/json/Json.h"
#include "core/packs/Categories.h"
#include "core/packs/PackManifest.h"
#include "core/packs/PackRegistry.h"
#include "gui/api/ToolInput.h"
#include "hum/caps/Actions.h"

namespace hum {

namespace {

constexpr const char* kReadOnly = "read";
constexpr const char* kUndoable = "edit";

class LiveBox : public ActionBox {
public:
    LiveBox(ModelHost& host, std::string node) : host_(host), node_(std::move(node)) {}
    double param(const std::string& name) const override { return host_.liveParamValue(node_, name); }

private:
    ModelHost& host_;
    std::string node_;
};

const std::vector<ActionDef>* declared(const std::string& cls) {
    const auto* m = PackRegistry::instance().classManifest(canonicalClass(cls));
    return m != nullptr ? &m->actions : nullptr;
}

using toolinput::asVar;
using toolinput::fromVar;

juce::String listOf(const std::vector<ActionDef>& actions) {
    juce::StringArray names;
    for (const auto& a : actions) names.add(a.name);
    return names.joinIntoString(", ");
}

std::optional<juce::String> argsFrom(const json::Value& input, ActionArgs& args) {
    for (const auto& [key, value] : input.members()) {
        if (value.isBool()) args.setNumber(key, value.truthy() ? 1.0 : 0.0);
        else if (value.isNumber()) args.setNumber(key, value.number());
        else if (value.isString()) args.setText(key, value.text());
        else if (!value.isNull()) return "error: `" + juce::String(key) + "` must be a number, a word or true/false";
    }
    return std::nullopt;
}

juce::String answerJson(const ActionAnswer& a) {
    auto* o = new juce::DynamicObject();
    o->setProperty("said", juce::String(a.said));
    for (const auto& [key, value] : a.numbers) o->setProperty(juce::Identifier(key), value);
    for (const auto& [key, text] : a.texts) o->setProperty(juce::Identifier(key), juce::String(text));
    return toolinput::jsonText(juce::var(o));
}

}

juce::var ToolRunner::actionNames(const std::string& cls) {
    const auto* actions = declared(cls);
    if (actions == nullptr || actions->empty()) return {};
    juce::Array<juce::var> names;
    for (const auto& a : *actions) names.add(juce::String(a.name));
    return names;
}

juce::String ToolRunner::actionsTool(const juce::var& in) {
    const auto node = toolinput::text(in, "name");
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr) return unknownNode(in["name"]);
    juce::Array<juce::var> list;
    if (const auto* actions = declared(cm->classRaw))
        for (const auto& a : *actions) {
            auto* o = new juce::DynamicObject();
            o->setProperty("name", juce::String(a.name));
            o->setProperty("permission", juce::String(a.permission));
            o->setProperty("description", juce::String(a.description));
            o->setProperty("input", asVar(a.input));
            o->setProperty("output", asVar(a.output));
            list.add(juce::var(o));
        }
    auto* root = new juce::DynamicObject();
    root->setProperty("box", juce::String(node));
    root->setProperty("class", juce::String(cm->classRaw));
    root->setProperty("actions", list);
    return toolinput::jsonText(juce::var(root));
}

juce::String ToolRunner::runActionTool(const juce::var& in) {
    const auto node = toolinput::text(in, "name");
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr) return unknownNode(in["name"]);
    const auto wanted = toolinput::text(in, "action");
    const auto* actions = declared(cm->classRaw);
    const ActionDef* def = nullptr;
    if (actions != nullptr)
        for (const auto& a : *actions)
            if (a.name == wanted) def = &a;
    if (def == nullptr) {
        if (actions == nullptr || actions->empty()) return "error: '" + juce::String(node) + "' offers no actions";
        return "error: '" + juce::String(node) + "' has no action '" + juce::String(wanted) + "'; it has: " + listOf(*actions);
    }
    auto input = fromVar(in["input"]);
    if (input.isNull()) input = json::Value::fromMembers({});
    if (const auto problems = api::schemaProblems(def->input, input); !problems.empty())
        return "error: the input does not fit " + juce::String(def->name) + ": " + toolinput::problemAt(problems.front());
    ActionArgs args;
    if (auto refused = argsFrom(input, args)) return *refused;
    auto* live = dynamic_cast<Actions*>(host_.liveOrganism(node));
    if (live == nullptr) return "error: '" + juce::String(node) + "' declares actions it cannot run";
    const auto answer = live->runAction(def->name, args, LiveBox(host_, node));
    if (!answer.refused.empty()) return "error: " + juce::String(answer.refused);
    if (def->permission != kReadOnly && !answer.setParams.empty()) {
        if (def->permission == kUndoable) host_.pushUndo();
        for (const auto& [param, value] : answer.setParams) host_.setParam(node, param, value);
        edited_ = true;
    }
    return answerJson(answer);
}

}

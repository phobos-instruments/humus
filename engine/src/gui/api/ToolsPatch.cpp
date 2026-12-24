// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <cmath>
#include <cstddef>
#include <map>
#include <optional>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/assistant/ControlShortlist.h"
#include "core/library/BankLibrary.h"
#include "core/packs/Categories.h"
#include "core/plugins/PluginHost.h"
#include "core/video/SceneControls.h"
#include "gui/editor/BankSlotSpec.h"
#include "gui/api/ControlRoutesJson.h"
#include "gui/api/DescribeOptions.h"
#include "gui/api/NoteValues.h"
#include "gui/api/ToolInput.h"
#include "gui/patcher/OrganismBlurb.h"
#include "hum/caps/Video.h"

namespace hum {

namespace {

std::optional<std::string> textGiven(const juce::var& in) {
    if (in.hasProperty("text")) return in["text"].toString().toStdString();
    if (in.hasProperty("value") && !in["value"].isVoid()) return in["value"].toString().toStdString();
    return std::nullopt;
}

juce::var namesOf(const juce::var& list) {
    juce::Array<juce::var> names;
    if (const auto* items = list.getArray())
        for (const auto& item : *items) names.add(item.isObject() ? item["name"] : item);
    return names;
}

const ParamDesc* descNamed(const std::string& cls, const std::string& param) {
    for (const auto& d : schemaFor(cls))
        if (d.name == param) return &d;
    return nullptr;
}

juce::String briefOf(const juce::String& described) {
    auto box = juce::JSON::parse(described);
    auto* o = box.getDynamicObject();
    if (o == nullptr) return described;
    if (o->hasProperty("params")) o->setProperty("params", namesOf(o->getProperty("params")));
    if (auto* scene = o->getProperty("scene_controls").getDynamicObject()) {
        scene->setProperty("controls", namesOf(scene->getProperty("controls")));
        scene->removeProperty("how");
    }
    o->setProperty("more", "describe gives each parameter's range and value");
    return toolinput::jsonText(box);
}

}

juce::String ToolRunner::removeTool(const juce::var& in) {
    const auto name = in["name"].toString().toStdString();
    if (!host_.model().byName(name))
        return pods::isPod(host_.model(), name) ? removePod(name) : unknownNode(in["name"]);
    host_.removeOrganism(name);
    edited_ = true;
    return "removed";
}

juce::String ToolRunner::renameTool(const juce::var& in) {
    const auto name = in["name"].toString().toStdString();
    if (!host_.model().byName(name))
        return pods::isPod(host_.model(), name) ? renamePod(name, in["new_name"].toString().toStdString())
                                                : unknownNode(in["name"]);
    const bool ok = host_.renameOrganism(name, in["new_name"].toString().toStdString());
    edited_ |= ok;
    return ok ? "renamed" : "error: name empty or already taken";
}

juce::String ToolRunner::replaceTool(const juce::var& in) {
    const auto name = in["name"].toString().toStdString();
    if (!host_.model().byName(name)) return unknownNode(in["name"]);
    const std::string cls = resolveClass(in["class"].toString().toStdString());
    if (cls.empty()) return unknownClass(in["class"].toString().toStdString());
    const auto n = host_.replaceOrganism(name, cls);
    edited_ = true;
    return n.empty() ? juce::String("error: could not replace") : "replaced";
}

juce::String ToolRunner::setParamTool(const ToolCall& c) {
    const auto& in = c.input;
    const std::string node = in["name"].toString().toStdString();
    const auto* cm = host_.model().byName(node);
    if (!cm) return unknownNode(in["name"]);
    const std::string param = paramOf(node, in["param"].toString());
    if (param.empty() && c.name == "set_param")
        if (auto done = setSceneControl(node, in["param"].toString(), (double) in["value"])) return *done;
    if (param.empty()) return notAParam(*cm, in["param"].toString());
    if (const auto* d = descNamed(cm->classRaw, param); d != nullptr && d->isNoteValue()) return setNoteValue(c, node, param);
    if (c.name == "set_param_text") {
        const auto given = textGiven(in);
        if (!given) return toolinput::wrong("text", "is missing: give the text or file path to set, or \"\" to empty it");
        std::string text = *given;
        if (const auto refused = fileTextRefusal(param, text)) return *refused;
        if (juce::String(text).startsWith(kAssetScheme) && banks::resolve(text, cm->displayClass) == text)
            return toolinput::wrong("text", "names nothing that comes with Humus or is in the Library: find_files lists what there is");
        host_.pushUndo();
        edited_ = true;
        host_.setParamText(node, param, text);
        return in.hasProperty("text") ? juce::String("set") : juce::String("set (read from value: set_param_text takes text)");
    }
    host_.pushUndo();
    edited_ = true;
    double v = (double) in["value"];
    for (const auto& d : schemaFor(cm->classRaw))
        if (d.name == param && !d.isText) v = juce::jlimit(d.min, d.max, v);
    host_.setParam(node, param, v);
    const juce::String done = "set to " + juce::String(v);
    if (!laneDrives(*cm, param)) return done;
    return done + ", but an automation lane drives " + juce::String(param)
           + " while the song plays and overrides this; change the lane with automate";
}

juce::String ToolRunner::setNoteValue(const ToolCall& c, const std::string& node, const std::string& param) {
    if (c.name == "set_param")
        return "error: " + juce::String(param) + " is a note value, not a number: set it with set_param_text, text "
               + notevalues::listed();
    const auto text = c.input["text"].toString().toStdString();
    if (!notevalues::offered(text)) return toolinput::wrong("text", "must be a note value: " + notevalues::listed());
    host_.pushUndo();
    edited_ = true;
    host_.setParamText(node, param, text);
    return juce::String("set");
}

juce::String ToolRunner::setTempoTool(const juce::var& in) {
    host_.pushUndo();
    host_.performTempo((double) in["bpm"]);
    edited_ = true;
    if (const auto* lane = tempoLane(); lane != nullptr && !lane->mute)
        return "tempo set, but the song's tempo lane decides the tempo while it plays: change it with automate, name \"tempo\"";
    return "tempo set";
}

juce::String ToolRunner::addTool(const juce::var& in) {
    const auto s = [](const juce::var& v) { return v.toString().toStdString(); };
    std::string cls = resolveClass(s(in["class"]));
    if (cls.empty()) return unknownClass(s(in["class"]));
    if (in.hasProperty("sizes")) {
        const auto sized = sizedClass(cls, in["sizes"]);
        if (!sized.error.empty()) return "error: " + juce::String(sized.error);
        cls = sized.cls;
    }
    const std::string pod = s(in["pod"]);
    if (!pod.empty() && !pods::isPod(host_.model(), pod))
        return unknownPod(pod);
    const int x = in.hasProperty("x") ? (int) in["x"] : 120 + 40 * (int) host_.model().organisms.size();
    const int y = in.hasProperty("y") ? (int) in["y"] : 120 + 30 * ((int) host_.model().organisms.size() % 8);
    auto name = host_.addOrganism(cls, {x, y}, pod);
    if (name.empty()) return "error: could not add";
    edited_ = true;
    juce::String named;
    if (const auto wanted = s(in["name"]); !wanted.empty()) {
        const auto full = pod.empty() ? wanted : pod + "/" + wanted;
        if (host_.renameOrganism(name, full)) name = full;
        else named = "; '" + juce::String(wanted) + "' is taken, so it kept its own name";
    }
    juce::String added = "added '" + juce::String(name) + "'"
                         + (pod.empty() ? juce::String(" on the top canvas") : " inside '" + juce::String(pod) + "'") + named;
    if ((bool) in["mix"]) added << "; " << addToMix(name);
    if (const auto played = playedBy(name); played.isNotEmpty()) added << "; " << played;
    return added + "\n" + briefOf(describeJson(name));
}

std::string ToolRunner::paramNamed(const std::string& cls, const juce::String& asked) {
    for (const auto& d : schemaFor(cls))
        if (juce::String(d.name).equalsIgnoreCase(asked)) return d.name;
    return {};
}

juce::String ToolRunner::unknownParam(const std::string& cls, const juce::String& display, const juce::String& asked) {
    if (PluginHost::instance().isPluginClass(cls))
        return "error: '" + asked + "' is not a control of " + display + " - describe it with filter words to find one";
    juce::StringArray all;
    for (const auto& d : schemaFor(cls)) all.add(d.name);
    return "error: '" + asked + "' is not a parameter of " + display + " - its params are: " + all.joinIntoString(", ");
}

juce::String ToolRunner::connectTool(const ToolCall& c) {
    const auto& in = c.input;
    const std::string src = in["src"].toString().toStdString(), dst = in["dst"].toString().toStdString();
    if (!host_.model().byName(src)) return unknownNode(in["src"]);
    if (!host_.model().byName(dst)) return unknownNode(in["dst"]);
    const bool paramLeftOut = in.hasProperty("param") && !(bool) in["video"] && meantNoteCord(src, dst);
    if (in.hasProperty("param") && !paramLeftOut) return controlCordTool(c);
    const int outlet = (int) in["outlet"], inlet = (int) in["inlet"];
    const bool midi = (bool) in["midi"] || paramLeftOut, video = (bool) in["video"];
    if (midi && video) return "error: a cord is MIDI or video, not both - give only one of `midi` and `video`";
    const auto& model = host_.model();
    const auto cordThere = [&] {
        for (const auto& cn : midi ? model.midiConnections : video ? model.videoConnections : model.connections)
            if (cn.src == src && cn.srcOutlet == outlet && cn.dst == dst && cn.dstInlet == inlet) return true;
        return false;
    };
    if (c.name == "connect") {
        if (video && (outlet < 0 || outlet >= host_.videoOutletsOf(src) || inlet < 0 || inlet >= host_.videoInletsOf(dst)))
            return "error: " + juce::String(src) + " has " + juce::String(host_.videoOutletsOf(src)) + " video outputs and "
                   + juce::String(dst) + " has " + juce::String(host_.videoInletsOf(dst))
                   + " video inputs, counted from 0 - describe gives video_inputs and video_outputs";
        if (const auto refused = video ? juce::String() : cordRefusal(src, dst, midi); refused.isNotEmpty()) return refused;
        if (midi) host_.connectMidi(src, outlet, dst, inlet);
        else if (video) host_.connectVideo(src, outlet, dst, inlet);
        else host_.connect(src, outlet, dst, inlet);
        if (!cordThere())
            return juce::String("error: Humus refused that cord - check the outlet and inlet exist (describe, list_patch) "
                                "and that it does not join a node to itself")
                   + (video ? "; describe gives video_inputs and video_outputs" : "");
        edited_ = true;
        return juce::String("connected")
               + (paramLeftOut ? " as a MIDI cord: '" + juce::String(src) + "' sends notes, so `param` was left out" : "")
               + (midi ? laneCordNote(src, outlet) : juce::String());
    }
    if (midi) host_.removeMidiConnection(src, outlet, dst, inlet);
    else if (video) host_.removeVideoConnection(src, outlet, dst, inlet);
    else host_.removeConnection(src, outlet, dst, inlet);
    edited_ = true;
    return "disconnected";
}

juce::String ToolRunner::patchJson() const {
    auto* root = new juce::DynamicObject();
    juce::Array<juce::var> nodes, cords, midiCords, videoCords;
    for (const auto& cm : host_.model().organisms) {
        auto* n = new juce::DynamicObject();
        n->setProperty("name", juce::String(cm.name));
        n->setProperty("class", juce::String(cm.displayClass));
        const auto p = host_.position(cm.name);
        n->setProperty("x", p.x);
        n->setProperty("y", p.y);
        nodes.add(juce::var(n));
    }
    for (const auto& cn : host_.model().connections) {
        auto* e = new juce::DynamicObject();
        e->setProperty("src", juce::String(cn.src));
        e->setProperty("outlet", cn.srcOutlet);
        e->setProperty("dst", juce::String(cn.dst));
        e->setProperty("inlet", cn.dstInlet);
        cords.add(juce::var(e));
    }
    for (const auto& cn : host_.model().midiConnections) {
        auto* e = new juce::DynamicObject();
        e->setProperty("src", juce::String(cn.src));
        e->setProperty("outlet", cn.srcOutlet);
        e->setProperty("dst", juce::String(cn.dst));
        e->setProperty("inlet", cn.dstInlet);
        midiCords.add(juce::var(e));
    }
    for (const auto& cn : host_.model().videoConnections) {
        auto* e = new juce::DynamicObject();
        e->setProperty("src", juce::String(cn.src));
        e->setProperty("outlet", cn.srcOutlet);
        e->setProperty("dst", juce::String(cn.dst));
        e->setProperty("inlet", cn.dstInlet);
        videoCords.add(juce::var(e));
    }
    root->setProperty("tempo", host_.tempo());
    root->setProperty("nodes", nodes);
    root->setProperty("connections", cords);
    root->setProperty("midi_connections", midiCords);
    root->setProperty("video_connections", videoCords);
    root->setProperty("control_connections", controlroutes::connectionsJson(const_cast<AssistantHost&>(host_)));
    root->setProperty("annotations", annotationsJson());
    return toolinput::jsonText(juce::var(root));
}

}

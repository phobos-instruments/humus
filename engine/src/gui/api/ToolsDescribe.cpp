// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <cmath>
#include <cstddef>
#include <map>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/assistant/ControlShortlist.h"
#include "core/packs/Categories.h"
#include "core/plugins/PluginHost.h"
#include "core/video/SceneControls.h"
#include "gui/editor/BankSlotSpec.h"
#include "gui/api/ControlRoutesJson.h"
#include "gui/api/DescribeOptions.h"
#include "gui/api/NoteValues.h"
#include "gui/api/ToolInput.h"
#include "gui/patcher/OrganismBlurb.h"
#include "gui/editor/SoundSlots.h"
#include "hum/caps/Video.h"

namespace hum {

namespace {

juce::var videoPinNames(const VideoPortNames* names, int count, bool outlets) {
    juce::Array<juce::var> list;
    bool named = false;
    for (int i = 0; i < count; ++i) {
        const auto name = names == nullptr ? std::string() : outlets ? names->videoOutletName(i) : names->videoInletName(i);
        named = named || !name.empty();
        list.add(juce::String(name));
    }
    return named ? juce::var(list) : juce::var();
}

void addVideoPins(juce::DynamicObject& root, AssistantHost& host, const std::string& node) {
    const int ins = host.videoInletsOf(node), outs = host.videoOutletsOf(node);
    if (ins <= 0 && outs <= 0) return;
    root.setProperty("video_inputs", ins);
    root.setProperty("video_outputs", outs);
    const auto* names = dynamic_cast<const VideoPortNames*>(host.liveOrganism(node));
    if (const auto in = videoPinNames(names, ins, false); !in.isVoid()) root.setProperty("video_input_names", in);
    if (const auto out = videoPinNames(names, outs, true); !out.isVoid()) root.setProperty("video_output_names", out);
}

std::string textOf(const OrganismModel* cm, const std::string& param);

juce::var noteValueJson(const ParamDesc& d, const OrganismModel* cm) {
    auto* p = new juce::DynamicObject();
    p->setProperty("name", juce::String(d.name));
    p->setProperty("type", "note value");
    p->setProperty("default", juce::String(d.text));
    if (cm != nullptr) {
        const auto held = textOf(cm, d.name);
        p->setProperty("current", juce::String(held.empty() ? d.text : held));
    }
    p->setProperty("options", notevalues::options());
    return juce::var(p);
}

std::string textOf(const OrganismModel* cm, const std::string& param) {
    if (cm == nullptr) return {};
    for (const auto& p : cm->properties)
        if (p.name == param) return p.text;
    return {};
}

}

juce::String ToolRunner::classesJson(bool about) const {
    auto* root = new juce::DynamicObject();
    for (const auto& cls : Registry::instance().classNames()) {
        if (!PackRegistry::instance().isClassEnabled(cls)) continue;
        const auto listed = categoryOf(cls);
        if (listed.empty()) continue;
        const juce::String cat(listed);
        auto existing = root->getProperty(cat);
        juce::Array<juce::var> list;
        if (existing.isArray()) list = *existing.getArray();
        juce::StringArray says;
        if (about) says.add(organismBlurb(cls));
        if (about && !soundslots::paramsOf(cls).empty()) says.add("[plays sound files you load]");
        says.removeEmptyStrings();
        list.add(says.isEmpty() ? juce::String(cls) : juce::String(cls) + ": " + says.joinIntoString(" "));
        root->setProperty(cat, list);
    }
    return toolinput::jsonText(juce::var(root));
}

juce::String ToolRunner::describeJson(const std::string& nameOrClass, const juce::String& filter) const {
    const auto* cm = host_.model().byName(nameOrClass);
    const std::string cls = cm ? cm->classRaw : nameOrClass;
    if (PluginHost::instance().isPluginClass(cls)) return describePlugin(nameOrClass, filter);
    const auto& schema = schemaFor(cls);
    if (schema.empty()) return "error: unknown node or class '" + juce::String(nameOrClass) + "'";
    const auto scene = cm ? sceneControlsJson(nameOrClass) : juce::var();
    const auto options = describeoptions::of(cls);
    const auto words = controls::wordsOf(filter.toStdString());
    juce::Array<juce::var> params;
    juce::StringArray emptyText;
    for (const auto& d : schema) {
        if (!scene.isVoid() && scenecontrols::isSceneStorage(d.name)) continue;
        if (!controls::holdsAny(d.name, words)) continue;
        const auto text = d.isText ? textOf(cm, d.name) : std::string();
        if (d.isNoteValue()) {
            params.add(noteValueJson(d, cm));
            continue;
        }
        if (d.isText && text.empty()) {
            emptyText.add(juce::String(d.name));
            continue;
        }
        auto* p = new juce::DynamicObject();
        p->setProperty("name", juce::String(d.name));
        if (d.isText) {
            p->setProperty("type", "text");
            p->setProperty("current", juce::String(text));
        } else {
            p->setProperty("min", d.min);
            p->setProperty("max", d.max);
            p->setProperty("default", d.def);
            if (d.isBool) p->setProperty("type", "bool");
            if (d.isEnum) p->setProperty("type", "enum");
            if (const auto o = options.find(d.name); o != options.end()) p->setProperty("options", o->second);
            if (cm) p->setProperty("current",
                                   const_cast<AssistantHost&>(host_).liveParamValue(nameOrClass, d.name));
            if (cm && laneDrives(*cm, d.name)) p->setProperty("automated", true);
        }
        params.add(juce::var(p));
    }
    if (!words.empty() && params.isEmpty() && emptyText.isEmpty())
        return "error: no parameter of " + juce::String(cls) + " holds '" + filter.trim()
               + "' - describe it without a filter to see them all";
    auto* root = new juce::DynamicObject();
    root->setProperty("class", juce::String(cls));
    if (const auto blurb = organismBlurb(cls); blurb.isNotEmpty()) root->setProperty("about", blurb);
    if (cm) {
        root->setProperty("audio_inputs", host_.inletsOf(nameOrClass));
        root->setProperty("audio_outputs", host_.outletsOf(nameOrClass));
        addVideoPins(*root, const_cast<AssistantHost&>(host_), nameOrClass);
        controlroutes::addTo(*root, const_cast<AssistantHost&>(host_), nameOrClass);
    }
    if (const auto sizes = sizesJson(cls); !sizes.isVoid()) root->setProperty("sizes", sizes);
    root->setProperty("params", params);
    if (const auto actions = actionNames(cls); !actions.isVoid()) root->setProperty("actions", actions);
    if (!emptyText.isEmpty()) root->setProperty("empty_text_params", emptyText.joinIntoString(" "));
    if (!scene.isVoid()) root->setProperty("scene_controls", scene);
    return toolinput::jsonText(juce::var(root));
}

}

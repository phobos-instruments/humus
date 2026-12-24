// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "core/assistant/ControlShortlist.h"
#include "core/plugins/PluginHost.h"
#include "core/plugins/PluginNode.h"
#include "gui/api/ControlRoutesJson.h"
#include "gui/api/ToolInput.h"

namespace hum {

namespace {

using toolinput::object;

constexpr int kListed = 20;
constexpr std::size_t kShownControls = 40;
constexpr int kUnranked = 99;
const char* const kFormatOrder[] = {"VST3", "AudioUnit", "CLAP"};
constexpr const char* kInstrument = "instrument";
constexpr const char* kEffect = "effect";

int formatRank(const juce::String& format) {
    int rank = 0;
    for (const auto* f : kFormatOrder) {
        if (format == f) return rank;
        ++rank;
    }
    return kUnranked;
}

juce::String formatWord(const juce::String& format) { return format == "AudioUnit" ? juce::String("AU") : format; }

bool holdsAll(const std::string& hay, const std::vector<std::string>& words) {
    for (const auto& w : words)
        if (!controls::holdsAny(hay, {w})) return false;
    return true;
}

}


juce::String ToolRunner::pluginsJson(const juce::var& in) const {
    const auto words = controls::wordsOf(in["words"].toString().toStdString());
    const auto kind = in["kind"].toString().toLowerCase();
    if (kind.isNotEmpty() && kind != kInstrument && kind != kEffect)
        return toolinput::wrong("kind", "must be 'instrument' or 'effect'");
    struct Found {
        juce::PluginDescription desc;
        juce::StringArray formats;
    };
    std::map<juce::String, Found> found;
    for (const auto& d : PluginHost::instance().knownPlugins().getTypes()) {
        if (kind.isNotEmpty() && d.isInstrument != (kind == kInstrument)) continue;
        if (!holdsAll((d.name + " " + d.manufacturerName + " " + d.category + " " + d.descriptiveName).toStdString(), words))
            continue;
        auto& f = found[(d.name + "|" + d.manufacturerName).toLowerCase()];
        f.formats.addIfNotAlreadyThere(formatWord(d.pluginFormatName));
        if (f.desc.name.isEmpty() || formatRank(d.pluginFormatName) < formatRank(f.desc.pluginFormatName)) f.desc = d;
    }
    juce::Array<juce::var> list;
    for (const auto& [key, f] : found) {
        if (list.size() >= kListed) break;
        list.add(object({{"name", f.desc.name},
                         {"maker", f.desc.manufacturerName},
                         {"kind", f.desc.isInstrument ? kInstrument : kEffect},
                         {"formats", f.formats.joinIntoString(", ")},
                         {"class", juce::String(PluginHost::classRawFor(f.desc))}}));
    }
    auto root = object({{"found", (int) found.size()}, {"plugins", list}});
    if ((int) found.size() > kListed) root.getDynamicObject()->setProperty("more", "add words to narrow the search");
    return toolinput::jsonText(root);
}

juce::String ToolRunner::describePlugin(const std::string& nameOrClass, const juce::String& filter) const {
    auto& host = const_cast<AssistantHost&>(host_);
    const auto* cm = host_.model().byName(nameOrClass);
    const std::string cls = cm != nullptr ? cm->classRaw : nameOrClass;
    const auto& schema = schemaFor(cls);
    if (schema.empty()) return "error: the plug-in '" + juce::String(nameOrClass) + "' could not be opened to read its controls";
    auto* node = cm != nullptr ? host.pluginNodeFor(nameOrClass) : nullptr;
    std::vector<std::string> shownNames;
    for (std::size_t i = 0; i < schema.size(); ++i) {
        auto label = node != nullptr ? node->paramLabel((int) i) : std::string();
        shownNames.push_back(label.empty() ? schema[i].name : std::move(label));
    }
    const auto list = controls::shortlist(shownNames, filter.toStdString(), kShownControls);
    juce::Array<juce::var> params;
    for (const auto i : list.shown) {
        auto p = object({{"name", juce::String(shownNames[i])}});
        if (cm != nullptr) {
            auto* o = p.getDynamicObject();
            o->setProperty("current", host.liveParamValue(nameOrClass, schema[i].name));
            if (node != nullptr)
                if (const auto text = node->paramText((int) i); !text.empty()) o->setProperty("shows", juce::String(text));
        }
        params.add(p);
    }
    auto root = object({{"class", juce::String(cls)}});
    auto* o = root.getDynamicObject();
    if (const auto desc = PluginHost::instance().descriptionFor(cls)) {
        o->setProperty("plugin", desc->name);
        o->setProperty("maker", desc->manufacturerName);
    }
    const auto& io = PluginHost::instance().ioFactsFor(cls);
    o->setProperty("takes_midi", io.acceptsMidi);
    o->setProperty("sends_midi", io.producesMidi);
    if (cm != nullptr) {
        o->setProperty("audio_inputs", host_.inletsOf(nameOrClass));
        o->setProperty("audio_outputs", host_.outletsOf(nameOrClass));
        controlroutes::addTo(*o, host, nameOrClass);
    }
    o->setProperty("values", "0 to 1 for every control; shows is the plug-in's own reading");
    o->setProperty("controls_named", list.named);
    if (filter.trim().isNotEmpty()) o->setProperty("controls_matching", list.matching);
    o->setProperty("params", params);
    if (list.matching > (int) list.shown.size())
        o->setProperty("more", juce::String(list.matching - (int) list.shown.size()) + " more; pass filter words to find them");
    if ((int) schema.size() >= PluginHost::kMaxParams)
        o->setProperty("reach", "Humus reaches the first " + juce::String(PluginHost::kMaxParams) + " of its parameters");
    return toolinput::jsonText(root);
}

std::string ToolRunner::paramOf(const std::string& node, const juce::String& asked) {
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr) return {};
    if (auto key = paramNamed(cm->classRaw, asked); !key.empty()) return key;
    const auto* plugin = host_.pluginNodeFor(node);
    if (plugin == nullptr) return {};
    const auto& schema = schemaFor(cm->classRaw);
    for (std::size_t i = 0; i < schema.size(); ++i)
        if (juce::String(plugin->paramLabel((int) i)).equalsIgnoreCase(asked)) return schema[i].name;
    return {};
}

}

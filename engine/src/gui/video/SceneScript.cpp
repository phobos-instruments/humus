// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/video/SceneScript.h"

#include <cstddef>

#include <juce_javascript/juce_javascript.h>

#include "gui/video/SceneScriptPrelude.h"

namespace hum {

namespace {

juce::var asVar(const SceneScript::Value& value) {
    if (value.comps == 1) return value.v[0];
    juce::Array<juce::var> parts;
    for (int i = 0; i < value.comps; ++i) parts.add(value.v[(std::size_t) i]);
    return parts;
}

std::map<std::string, SceneScript::Value> valuesIn(const juce::var& object) {
    std::map<std::string, SceneScript::Value> out;
    if (auto* o = object.getDynamicObject())
        for (const auto& [name, list] : o->getProperties()) {
            SceneScript::Value value;
            if (const auto* parts = list.getArray()) {
                value.comps = juce::jlimit(1, 4, parts->size());
                for (int i = 0; i < value.comps; ++i) value.v[(std::size_t) i] = (float) (double) (*parts)[i];
            }
            out[name.toString().toStdString()] = value;
        }
    return out;
}

}

SceneScript::SceneScript(const juce::String& code, const std::map<std::string, Range>& ranges,
                         const std::map<std::string, Value>& startingInputs)
    : js_(std::make_unique<juce::JavascriptEngine>()) {
    js_->maximumExecutionTime = juce::RelativeTime(kLongestCallSeconds);
    auto* bounds = new juce::DynamicObject();
    for (const auto& [name, range] : ranges) {
        juce::Array<juce::var> pair{range.lo, range.hi};
        bounds->setProperty(juce::Identifier(juce::String(name)), pair);
    }
    const juce::String start = "__humStart(" + juce::JSON::toString(juce::var(bounds), true) + ", "
                               + inputsJson(startingInputs) + ");";
    for (const auto& source : {juce::String(scenescript::prelude()), start, code, juce::String("__humSetup();")})
        if (auto r = js_->execute(source); r.failed()) {
            fail(r);
            return;
        }
}

SceneScript::~SceneScript() = default;

void SceneScript::fail(const juce::Result& r) { error_ = r.getErrorMessage().isNotEmpty() ? r.getErrorMessage() : "the script stopped"; }

juce::String SceneScript::inputsJson(const std::map<std::string, Value>& inputs) {
    auto* object = new juce::DynamicObject();
    for (const auto& [name, value] : inputs) object->setProperty(juce::Identifier(juce::String(name)), asVar(value));
    return juce::JSON::toString(juce::var(object), true);
}

SceneScript::Frame SceneScript::frame(const std::map<std::string, Value>& inputs, float dt) {
    Frame out;
    if (!running()) return out;
    juce::Result r = juce::Result::ok();
    const auto said = js_->evaluate("__humFrame(" + inputsJson(inputs) + ", " + juce::String(dt) + ")", &r);
    if (r.failed()) {
        fail(r);
        return out;
    }
    const auto parsed = juce::JSON::parse(said.toString());
    out.uniforms = valuesIn(parsed["uniforms"]);
    out.controls = valuesIn(parsed["controls"]);
    return out;
}

}

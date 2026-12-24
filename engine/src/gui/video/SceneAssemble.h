// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/app/AppPaths.h"
#include "core/video/GlslIncludes.h"
#include "core/video/IsfParse.h"
#include "core/video/ShkShim.h"
#include "core/video/SsfShim.h"
#include "gui/video/PackageInputs.h"
#include "gui/video/SceneScript.h"
#include "gui/video/VisualPlan.h"

namespace hum {

inline const char* sceneHumPreamble() {
    return
        "varying vec2 uv;\n"
        "uniform vec2 hum_Resolution;\n"
        "uniform float hum_Time, hum_Beat, hum_BPM, hum_OnBeat;\n"
        "uniform float hum_Level, hum_Brightness;\n"
        "uniform float hum_Bands[8];\n"
        "uniform float hum_Knob1, hum_Knob2, hum_Knob3, hum_Knob4;\n"
        "uniform sampler2D hum_Wave, hum_Spectrum;\n"
        "uniform sampler2D hum_Input, hum_Feedback;\n";
}

inline const char* sceneVertexSrc() {
    return
        "attribute vec2 pos;\n"
        "varying vec2 uv;\n"
        "void main() { uv = pos * 0.5 + 0.5; gl_Position = vec4(pos, 0.0, 1.0); }\n";
}

struct AssembledScene {
    visual::SceneSpec spec;
    std::vector<isf::Input> isfInputs;
    std::vector<ssf::Control> ssfControls;
    std::vector<ssf::Transition> transitions;
    std::shared_ptr<SceneScript> script;
    bool ssf = false;
    bool shk = false;
    juce::String parseError;
};

inline AssembledScene assembleScene(const juce::String& text) {
    AssembledScene a;
    if (text.isEmpty()) {
        a.spec = {{}, "hum_Wave", "hum_Spectrum"};
        return a;
    }
    if (isf::looksLikeIsf(text)) {
        auto sc = isf::parse(text);
        if (!sc.valid) {
            a.parseError = sc.error;
            return a;
        }
        a.isfInputs = std::move(sc.inputs);
        a.spec = {sc.fragment, sc.audioTex, sc.fftTex};
        return a;
    }
    if (ssf::looksLikeSsf(text)) {
        a.ssf = true;
        auto sc = ssf::wrap(text);
        a.spec = {sc.fragment, {}, "syn_Spectrum", sc.passes, sc.buffers};
        a.spec.wantsFinal = text.contains("syn_FinalPass");
        a.spec.wantsUnder = ssf::usesMedia(text);
        return a;
    }
    if (shk::looksLikeShk(text)) {
        a.shk = true;
        a.spec.fragment = shk::wrap(text);
        a.spec.wantsUnder = true;
        return a;
    }
    a.spec = {assembleGlsl(sceneHumPreamble(), text), "hum_Wave", "hum_Spectrum"};
    a.spec.wantsUnder = text.contains("hum_Input");
    a.spec.wantsFinal = text.contains("hum_Feedback");
    return a;
}

inline constexpr float kFirstFrameSeconds = 1.0f / 60.0f;
inline constexpr float kTempoBeforeAnyBeat = 120.0f;

inline std::map<std::string, SceneScript::Value> startingInputs(const std::vector<ssf::Control>& controls) {
    std::map<std::string, SceneScript::Value> in;
    for (const auto& c : controls) {
        SceneScript::Value v;
        v.comps = c.comps;
        for (int i = 0; i < 4; ++i) v.v[(std::size_t) i] = c.def[i];
        in[c.name.toStdString()] = v;
    }
    visual::Step still;
    still.bpm = kTempoBeforeAnyBeat;
    PackageHits none;
    for (const auto& [name, value] : packageInputs(still, none, kFirstFrameSeconds))
        in[name] = {{value, 0.0f, 0.0f, 0.0f}, 1};
    in["TIME"] = {};
    return in;
}

inline std::map<std::string, SceneScript::Range> rangesOf(const std::vector<ssf::Control>& controls) {
    std::map<std::string, SceneScript::Range> out;
    for (const auto& c : controls) out[c.name.toStdString()] = {c.lo, c.hi};
    return out;
}

inline juce::String missingIncludes(const std::vector<std::string>& missing) {
    juce::StringArray names;
    for (const auto& m : missing) names.addIfNotAlreadyThere(juce::String(m));
    return "cannot find " + names.joinIntoString(", ")
           + ", looked beside the scene and in a lib folder above it";
}

inline AssembledScene assembleSceneFile(const juce::File& f) {
    if (!f.isDirectory()) {
        const auto expanded = glslinclude::expand(f.loadFileAsString().toStdString(), pathOf(f.getParentDirectory()));
        auto a = assembleScene(juce::String(expanded.text));
        if (!expanded.missing.empty() && a.parseError.isEmpty()) a.parseError = missingIncludes(expanded.missing);
        return a;
    }
    AssembledScene a;
    const auto main = f.getChildFile("main.glsl").loadFileAsString();
    if (main.isEmpty()) {
        a.parseError = "no main.glsl inside " + f.getFileName();
        return a;
    }
    const auto expanded = glslinclude::expand(main.toStdString(), pathOf(f));
    if (!expanded.missing.empty()) {
        a.parseError = missingIncludes(expanded.missing);
        return a;
    }
    const auto glsl = juce::String(expanded.text);
    const auto json = juce::JSON::parse(f.getChildFile("scene.json").loadFileAsString());
    const auto code = f.getChildFile("script.js").loadFileAsString();
    std::vector<ssf::ScriptUniform> seen;
    if (code.isNotEmpty()) {
        const auto controls = ssf::controlsIn(json);
        const auto start = startingInputs(controls);
        a.script = std::make_shared<SceneScript>(code, rangesOf(controls), start);
        for (const auto& [name, value] : a.script->frame(start, kFirstFrameSeconds).uniforms)
            seen.push_back({name, value.comps});
    }
    auto sc = ssf::wrapPackage(glsl, json, code, seen);
    a.ssf = true;
    a.ssfControls = std::move(sc.controls);
    a.transitions = std::move(sc.transitions);
    a.spec = {sc.fragment, {}, "syn_Spectrum", sc.passes, sc.buffers};
    a.spec.wantsFinal = glsl.contains("syn_FinalPass");
    a.spec.wantsUnder = ssf::usesMedia(glsl);
    for (const auto& im : sc.images) {
        auto img = juce::ImageFileFormat::loadFrom(f.getChildFile(im.path));
        if (img.isValid()) a.spec.images.push_back({im.name, std::move(img)});
    }
    return a;
}

}

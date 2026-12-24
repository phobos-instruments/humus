// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include <juce_core/juce_core.h>

#include "core/video/GlslNames.h"
#include "core/video/IsfParse.h"
#include "core/video/SsfLibrary.h"
#include "core/video/SsfScriptScan.h"
#include "core/video/SsfTransitions.h"

namespace hum {
namespace ssf {

inline bool looksLikeSsf(const juce::String& src) {
    return src.contains("renderMain") && !src.contains("void main(");
}

inline constexpr float kNoMedia = 0.0f;
inline constexpr float kMediaIsVideo = 2.0f;

inline bool usesMedia(const juce::String& src) {
    for (const char* word : {"syn_Media", "Media(", "MediaAsMask(", "_isMediaActive", "_edgeDetectSobelMedia"})
        if (src.contains(word)) return true;
    return false;
}

struct Control {
    juce::String name;
    int comps = 1;
    float def[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    float lo = 0.0f, hi = 1.0f;
};

struct SceneImage {
    juce::String name;
    juce::String path;
};

struct Scene {
    juce::String fragment;
    int passes = 1;
    juce::StringArray buffers;
    std::vector<Control> controls;
    std::vector<SceneImage> images;
    std::vector<Transition> transitions;
    std::vector<ScriptUniform> scriptUniforms;
};

inline int countPasses(const juce::String& src) {
    int maxIdx = 0;
    for (int at = src.indexOf("PASSINDEX"); at >= 0;
         at = src.indexOf(at + 9, "PASSINDEX")) {
        int i = at + 9;
        while (i < src.length() && (src[i] == ' ' || src[i] == '=')) ++i;
        int n = 0;
        bool any = false;
        while (i < src.length() && src[i] >= '0' && src[i] <= '9') {
            n = n * 10 + (src[i] - '0');
            any = true;
            ++i;
        }
        if (any) maxIdx = juce::jmax(maxIdx, n);
    }
    return maxIdx + 1;
}

inline juce::StringArray findBuffers(const juce::String& src) {
    juce::StringArray out;
    for (char c = 'A'; c <= 'Z'; ++c)
        if (src.contains("buff" + juce::String::charToString((juce::juce_wchar) c)))
            out.add("buff" + juce::String::charToString((juce::juce_wchar) c));
    return out;
}

inline Scene wrapWith(const juce::String& src, Scene sc) {
    juce::String pre;
    if (!src.contains("#version")) pre << "#version 120\n";
    pre <<
        "uniform vec2 RENDERSIZE;\n"
        "vec2 _uv, _uvc, _xy;\n"
        "uniform float TIME;\n"
        "uniform float TIMEDELTA;\n"
        "uniform float FRAMECOUNT;\n"
        "uniform float syn_Time;\n"
        "uniform float syn_BPM;\n"
        "uniform float syn_BeatTime;\n"
        "uniform float syn_OnBeat;\n"
        "uniform float syn_RandomOnBeat;\n"
        "uniform float syn_BPMSin;\n"
        "uniform float syn_BPMSin2;\n"
        "uniform float syn_BPMSin4;\n"
        "uniform float syn_BPMTri;\n"
        "uniform float syn_BPMTri2;\n"
        "uniform float syn_BPMTri4;\n"
        "uniform float syn_BPMTwitcher;\n"
        "uniform float syn_ToggleOnBeat;\n"
        "uniform float syn_FadeInOut;\n"
        "uniform float syn_Level;\n"
        "uniform float syn_BassLevel;\n"
        "uniform float syn_MidLevel;\n"
        "uniform float syn_MidHighLevel;\n"
        "uniform float syn_HighLevel;\n"
        "uniform float syn_BassHits;\n"
        "uniform float syn_MidHits;\n"
        "uniform float syn_MidHighHits;\n"
        "uniform float syn_HighHits;\n"
        "uniform float syn_Hits;\n"
        "uniform float syn_BassPresence;\n"
        "uniform float syn_MidPresence;\n"
        "uniform float syn_MidHighPresence;\n"
        "uniform float syn_HighPresence;\n"
        "uniform float syn_Intensity;\n"
        "uniform float syn_Presence;\n"
        "#define syn_BassTime syn_Time\n"
        "#define syn_MidTime syn_Time\n"
        "#define syn_MidHighTime syn_Time\n"
        "#define syn_HighTime syn_Time\n"
        "#define syn_CurvedTime syn_Time\n"
        "uniform float syn_PassIndex;\n"
        "#define PASSINDEX int(syn_PassIndex)\n"
        "uniform sampler2D syn_Spectrum;\n"
        "uniform float syn_MediaType;\n"
        "uniform sampler2D syn_UserImage;\n"
        "uniform sampler2D syn_Media;\n"
        "uniform sampler2D syn_FinalPass;\n";
    pre << library();
    for (const auto& b : sc.buffers)
        if (b.isNotEmpty()) pre << "uniform sampler2D " << b << ";\n";
    for (const auto& c : sc.controls)
        pre << "uniform "
            << (c.comps == 4 ? "vec4" : c.comps == 3 ? "vec3"
                : c.comps == 2 ? "vec2" : "float")
            << " " << c.name << ";\n";
    for (const auto& im : sc.images)
        pre << "uniform sampler2D " << im.name << ";\n";
    const auto body = src.toStdString();
    const auto active = glslnames::activeCode(body);
    auto undeclared = [&active, &sc](const std::string& name) {
        for (const auto& c : sc.controls)
            if (c.name.toStdString() == name) return false;
        return !glslnames::declaredIn(active, name);
    };
    for (const auto& t : sc.transitions)
        if (undeclared(t.name)) pre << "uniform float " << juce::String(t.name) << ";\n";
    for (const auto& u : sc.scriptUniforms)
        if (undeclared(u.name)) {
            const int width = u.comps != kWidthUnknown ? u.comps : glslnames::usedWidth(body, u.name);
            const auto written = glslnames::typeDeclaredAnywhere(body, u.name);
            pre << "uniform "
                << (!written.empty() ? juce::String(written)
                    : width == 1     ? juce::String("float")
                                     : "vec" + juce::String(width))
                << " " << juce::String(u.name) << ";\n";
        }

    sc.fragment = assembleGlsl(pre, src + "\nvoid main() {\n"
                                          "    _xy = gl_FragCoord.xy;\n"
                                          "    _uv = _xy / RENDERSIZE;\n"
                                          "    _uvc = (_uv * 2.0 - 1.0) * vec2(RENDERSIZE.x / max(RENDERSIZE.y, 1.0), 1.0);\n"
                                          "    gl_FragColor = renderMain();\n"
                                          "}\n");
    return sc;
}

inline Scene wrap(const juce::String& src) {
    Scene sc;
    sc.passes = countPasses(src);
    sc.buffers = findBuffers(src);
    return wrapWith(src, std::move(sc));
}

inline std::vector<Transition> transitionsIn(const juce::var& json) {
    std::vector<Transition> out;
    if (const auto* hard = json["HARD_TRANSITIONS"].getArray())
        for (const auto& h : *hard) {
            Transition t;
            t.name = h["UNIFORM"].toString().trim().toStdString();
            if (const auto* vs = h["VALUES"].getArray())
                for (const auto& v : *vs) t.values.push_back((float) (double) v);
            if (!t.name.empty() && !t.values.empty()) out.push_back(std::move(t));
        }
    if (const auto* smooth = json["SMOOTH_TRANSITIONS"].getArray())
        for (const auto& group : *smooth)
            if (const auto* names = group["UNIFORMS"].getArray())
                for (const auto& n : *names) {
                    Transition t;
                    t.name = n.toString().trim().toStdString();
                    t.smooth = true;
                    if (group["DURATION"].isDouble() || group["DURATION"].isInt())
                        t.seconds = (double) group["DURATION"];
                    if (!t.name.empty()) out.push_back(std::move(t));
                }
    return out;
}

inline float firstNumber(const juce::var& v, float otherwise) {
    if (const auto* parts = v.getArray()) return parts->isEmpty() ? otherwise : (float) (double) (*parts)[0];
    return v.isDouble() || v.isInt() || v.isInt64() ? (float) (double) v : otherwise;
}

inline std::vector<Control> controlsIn(const juce::var& json) {
    std::vector<Control> out;
    if (const auto* cs = json["CONTROLS"].getArray())
        for (const auto& cv : *cs) {
            Control c;
            c.name = cv["NAME"].toString().trim();
            if (c.name.isEmpty()) continue;
            const auto type = cv["TYPE"].toString();
            c.comps = type.startsWith("xy") ? 2 : type.startsWith("color") ? 3 : 1;
            if (const auto* arr = cv["DEFAULT"].getArray()) {
                for (int i = 0; i < 4 && i < arr->size(); ++i)
                    c.def[i] = (float) (double) (*arr)[i];
            } else if (!cv["DEFAULT"].isVoid()) {
                c.def[0] = (float) (double) cv["DEFAULT"];
            }
            c.lo = firstNumber(cv["MIN"], 0.0f);
            c.hi = firstNumber(cv["MAX"], 1.0f);
            out.push_back(std::move(c));
        }
    return out;
}

inline std::vector<ScriptUniform> mergedUniforms(std::vector<ScriptUniform> seen, const std::vector<ScriptUniform>& read) {
    for (const auto& r : read) {
        bool known = false;
        for (const auto& s : seen) known = known || s.name == r.name;
        if (!known) seen.push_back(r);
    }
    return seen;
}

inline Scene wrapPackage(const juce::String& src, const juce::var& json, const juce::String& script = {},
                         const std::vector<ScriptUniform>& seenRunning = {}) {
    Scene sc;
    sc.transitions = transitionsIn(json);
    sc.scriptUniforms = mergedUniforms(seenRunning, scriptUniforms(script.toStdString()));
    if (const auto* ps = json["PASSES"].getArray()) {
        for (const auto& p : *ps) sc.buffers.add(p["TARGET"].toString().trim());
        sc.passes = ps->size() + 1;
    } else {
        sc.passes = countPasses(src);
        sc.buffers = findBuffers(src);
    }
    sc.controls = controlsIn(json);
    if (const auto* is = json["IMAGES"].getArray())
        for (const auto& iv : *is) {
            SceneImage im;
            im.name = iv["NAME"].toString().trim();
            im.path = iv["PATH"].toString().trim();
            if (im.name.isNotEmpty() && im.path.isNotEmpty())
                sc.images.push_back(std::move(im));
        }
    return wrapWith(src, std::move(sc));
}

}
}

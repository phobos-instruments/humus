// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cctype>
#include <cstddef>
#include <regex>
#include <string>
#include <vector>

#include "core/json/Json.h"
#include "core/video/GlslNames.h"
#include "core/video/SceneControls.h"

namespace hum::scenecontrols {

inline float firstNumberOf(const json::Value& v, float otherwise) {
    if (v.isArray()) return v.items().empty() || !v.items()[0].isNumber() ? otherwise : (float) v.items()[0].number();
    if (v.isBool()) return v.truthy() ? 1.0f : 0.0f;
    return v.isNumber() ? (float) v.number() : otherwise;
}

inline void readDefaults(const json::Value& v, Control& c) {
    if (v.isArray()) {
        for (std::size_t i = 0; i < 4 && i < v.items().size(); ++i)
            if (v.items()[i].isNumber()) c.def[i] = (float) v.items()[i].number();
    } else if (v.isNumber() || v.isBool()) {
        c.def[0] = firstNumberOf(v, 0.0f);
    }
}

inline void readMenu(const json::Value& in, Control& c) {
    for (const auto& l : in["LABELS"].items()) c.labels.push_back(l.isString() ? l.text() : std::string());
    for (const auto& v : in["VALUES"].items())
        if (v.isNumber()) c.values.push_back(v.number());
}

inline Kind kindOfSceneType(const std::string& type) {
    const auto word = type.substr(0, type.find(' '));
    if (word == "toggle") return Kind::Toggle;
    if (word == "bang") return type.find("counter") != std::string::npos ? Kind::Counter : Kind::Button;
    if (word == "xy") return Kind::XY;
    if (word == "color") return Kind::Colour;
    if (word == "dropdown") return Kind::Menu;
    return Kind::Fader;
}

inline std::vector<Control> fromSceneJson(const json::Value& scene) {
    std::vector<Control> out;
    for (const auto& in : scene["CONTROLS"].items()) {
        Control c;
        c.name = in["NAME"].text();
        while (!c.name.empty() && std::isspace((unsigned char) c.name.back())) c.name.pop_back();
        if (c.name.empty()) continue;
        c.label = c.name;
        c.group = in["UI_GROUP"].text();
        c.kind = kindOfSceneType(in["TYPE"].text());
        c.lo = firstNumberOf(in["MIN"], 0.0f);
        c.hi = firstNumberOf(in["MAX"], 1.0f);
        c.comps = c.kind == Kind::XY ? 2 : c.kind == Kind::Colour ? 3 : 1;
        readDefaults(in["DEFAULT"], c);
        if (c.kind == Kind::Menu) readMenu(in, c);
        out.push_back(std::move(c));
    }
    return out;
}

inline json::Value isfHeader(const std::string& src) {
    const auto open = src.find("/*");
    if (open == std::string::npos) return {};
    const auto close = src.find("*/", open + 2);
    if (close == std::string::npos) return {};
    auto v = json::parse(std::string_view(src).substr(open + 2, close - open - 2));
    return v.isObject() ? v : json::Value();
}

inline std::vector<Control> fromIsf(const json::Value& header) {
    std::vector<Control> out;
    int floats = 0;
    for (const auto& in : header["INPUTS"].items()) {
        const auto type = in["TYPE"].text();
        Control c;
        c.name = in["NAME"].text();
        c.label = in.has("LABEL") && !in["LABEL"].text().empty() ? in["LABEL"].text() : c.name;
        if (c.name.empty()) continue;
        if (type == "bool" || type == "event") {
            c.kind = type == "bool" ? Kind::Toggle : Kind::Button;
            c.whole = true;
            readDefaults(in["DEFAULT"], c);
        } else if (type == "long") {
            c.kind = Kind::Menu;
            c.whole = true;
            readMenu(in, c);
            readDefaults(in["DEFAULT"], c);
        } else if (type == "color") {
            c.kind = Kind::Colour;
            c.comps = 4;
            c.def = {1.0f, 1.0f, 1.0f, 1.0f};
            readDefaults(in["DEFAULT"], c);
        } else if (type == "point2D") {
            c.kind = Kind::XY;
            c.comps = 2;
            c.lo = firstNumberOf(in["MIN"], 0.0f);
            c.hi = firstNumberOf(in["MAX"], 1.0f);
            c.def = {(float) (c.lo + c.hi) * 0.5f, (float) (c.lo + c.hi) * 0.5f, 0.0f, 0.0f};
            readDefaults(in["DEFAULT"], c);
        } else if (type == "float") {
            const bool ranged = in.has("MIN") && in.has("MAX");
            c.lo = ranged ? in["MIN"].number() : 0.0;
            c.hi = ranged ? in["MAX"].number() : 1.0;
            c.def[0] = (float) (ranged ? (c.lo + c.hi) * 0.5 : 0.5);
            readDefaults(in["DEFAULT"], c);
            if (floats < 4) c.formerParam = "Knob" + std::to_string(++floats);
        } else {
            continue;
        }
        out.push_back(std::move(c));
    }
    return out;
}

inline bool hostSets(const std::string& n) {
    for (const char* prefix : {"hum_", "syn_", "_"})
        if (n.rfind(prefix, 0) == 0) return true;
    for (const char* exact : {"TIME", "TIMEDELTA", "FRAMEINDEX", "FRAMECOUNT", "PASSINDEX", "DATE", "RENDERSIZE",
                              "a_size", "time", "resolution", "mouse", "u_time", "u_resolution", "u_mouse"})
        if (n == exact) return true;
    return n.size() > 1 && n[0] == 'i' && std::isupper((unsigned char) n[1]);
}

inline std::vector<float> numbersIn(const std::string& text) {
    std::vector<float> out;
    const auto bare = std::regex_replace(text, std::regex("[A-Za-z_]\\w*"), " ");
    const std::regex number("[-+]?(?:\\d+\\.?\\d*|\\.\\d+)(?:[eE][-+]?\\d+)?");
    for (std::sregex_iterator it(bare.begin(), bare.end(), number), end; it != end; ++it)
        out.push_back(std::stof(it->str()));
    return out;
}

inline Control uniformControl(const std::string& type, const std::string& name, const std::string& init) {
    Control c;
    c.name = name;
    c.label = name;
    const auto given = numbersIn(init);
    auto take = [&given, &c](int count, float otherwise) {
        for (int i = 0; i < count; ++i)
            c.def[(std::size_t) i] = i < (int) given.size() ? given[(std::size_t) i]
                                                           : (given.size() == 1 ? given[0] : otherwise);
    };
    if (type == "bool") {
        c.kind = Kind::Toggle;
        c.whole = true;
        c.def[0] = init.find("true") != std::string::npos ? 1.0f : 0.0f;
    } else if (type == "int") {
        c.whole = true;
        c.hi = 10.0;
        take(1, 0.0f);
    } else if (type == "vec2") {
        c.kind = Kind::XY;
        c.comps = 2;
        take(2, 0.5f);
    } else if (type == "vec3" || type == "vec4") {
        c.kind = Kind::Colour;
        c.comps = type == "vec3" ? 3 : 4;
        take(4, 1.0f);
    } else {
        take(1, 0.5f);
    }
    return c;
}

inline std::vector<Control> fromUniforms(const std::string& src) {
    std::vector<Control> out;
    const auto code = glslnames::activeCode(src);
    const std::regex decl("\\buniform\\s+(?:(?:lowp|mediump|highp)\\s+)?(float|int|bool|vec[234])\\s+([^;]+);");
    const std::regex item("^\\s*([A-Za-z_]\\w*)\\s*(?:=\\s*(.*))?$");
    for (std::sregex_iterator it(code.begin(), code.end(), decl), end; it != end; ++it) {
        const auto type = (*it)[1].str();
        const auto list = (*it)[2].str();
        std::size_t from = 0;
        int depth = 0;
        for (std::size_t i = 0; i <= list.size(); ++i) {
            if (i < list.size() && list[i] == '(') ++depth;
            if (i < list.size() && list[i] == ')') --depth;
            if (i < list.size() && (list[i] != ',' || depth > 0)) continue;
            std::smatch m;
            const auto one = list.substr(from, i - from);
            from = i + 1;
            if (one.find('[') != std::string::npos || !std::regex_match(one, m, item)) continue;
            const auto name = m[1].str();
            if (hostSets(name)) continue;
            bool seen = false;
            for (const auto& c : out) seen = seen || c.name == name;
            if (!seen) out.push_back(uniformControl(type, name, m[2].str()));
        }
    }
    return out;
}

inline std::vector<Control> knobsRead(const std::string& src, bool all) {
    std::vector<Control> out;
    for (int k = 1; k <= 4; ++k) {
        if (!all && src.find("hum_Knob" + std::to_string(k)) == std::string::npos) continue;
        Control c;
        c.name = "hum_Knob" + std::to_string(k);
        c.label = "Knob " + std::to_string(k);
        c.param = "Knob" + std::to_string(k);
        c.def[0] = 0.5f;
        out.push_back(std::move(c));
    }
    return out;
}

}

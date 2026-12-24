// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace hum::glslcore {

inline constexpr int kCoreFloor = 150;
inline constexpr int kPreferred = 330;
inline constexpr const char* kFragOut = "hum_FragColor";

inline bool identChar(char c) { return std::isalnum((unsigned char) c) != 0 || c == '_'; }

inline std::string replaceWord(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t at = s.find(from); at != std::string::npos; at = s.find(from, at)) {
        const std::size_t end = at + from.size();
        const bool alone = (at == 0 || !identChar(s[at - 1])) && (end >= s.size() || !identChar(s[end]));
        if (!alone) {
            at = end;
            continue;
        }
        s.replace(at, from.size(), to);
        at += to.size();
    }
    return s;
}

inline std::string trimmed(const std::string& line) {
    const auto a = line.find_first_not_of(" \t\r");
    if (a == std::string::npos) return {};
    return line.substr(a, line.find_last_not_of(" \t\r") - a + 1);
}

struct Declared {
    int number = 0;
    bool es = false;
};

inline Declared declaredVersion(const std::string& directive) {
    Declared d;
    std::istringstream in(directive.substr(directive.find("version") + 7));
    in >> d.number;
    std::string profile;
    in >> profile;
    d.es = profile == "es";
    return d;
}

inline int languageCeiling(double contextLanguage) {
    return (int) std::lround(contextLanguage * 100.0);
}

inline bool isCore(double contextLanguage) { return languageCeiling(contextLanguage) >= kCoreFloor; }

inline int chosenVersion(const Declared& d, int ceiling) {
    if (!d.es && d.number >= kPreferred && d.number <= ceiling) return d.number;
    return ceiling >= kPreferred ? kPreferred : kCoreFloor;
}

inline std::vector<std::string> linesOf(const std::string& src) {
    std::vector<std::string> out;
    std::string line;
    std::istringstream in(src);
    while (std::getline(in, line)) out.push_back(line);
    return out;
}

inline bool isShimTextureAlias(const std::string& t) {
    return t == "#define texture texture2D";
}

inline std::string modernCalls(std::string s) {
    static const std::pair<const char*, const char*> renames[] = {
        {"texture2DRect", "texture"},       {"texture2DProjLod", "textureProjLod"},
        {"texture2DProj", "textureProj"},   {"texture2DLod", "textureLod"},
        {"texture2D", "texture"},           {"textureCubeLod", "textureLod"},
        {"textureCube", "texture"},
    };
    for (const auto& [from, to] : renames) s = replaceWord(std::move(s), from, to);
    return s;
}

inline std::string upgrade(const std::string& src, double contextLanguage, bool fragment) {
    if (!isCore(contextLanguage)) return src;
    Declared declared;
    std::string extensions, body;
    for (const auto& line : linesOf(src)) {
        const auto t = trimmed(line);
        if (t.rfind("#version", 0) == 0) {
            declared = declaredVersion(t);
            continue;
        }
        if (isShimTextureAlias(t) || t.rfind("#extension GL_ARB_texture_rectangle", 0) == 0) continue;
        if (t.rfind("#extension", 0) == 0) {
            extensions += line + "\n";
            continue;
        }
        body += line + "\n";
    }
    body = modernCalls(std::move(body));
    if (fragment) {
        body = replaceWord(std::move(body), "varying", "in");
        auto at = body.find("gl_FragData[0]");
        for (; at != std::string::npos; at = body.find("gl_FragData[0]", at)) body.replace(at, 14, kFragOut);
        body = replaceWord(std::move(body), "gl_FragColor", kFragOut);
    } else {
        body = replaceWord(std::move(body), "attribute", "in");
        body = replaceWord(std::move(body), "varying", "out");
    }
    std::string out = "#version " + std::to_string(chosenVersion(declared, languageCeiling(contextLanguage))) + "\n";
    out += extensions;
    if (fragment && body.find(kFragOut) != std::string::npos) out += std::string("out vec4 ") + kFragOut + ";\n";
    return out + body;
}

}

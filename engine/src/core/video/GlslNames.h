// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace hum::glslnames {

inline std::string withoutComments(const std::string& src) {
    std::string out;
    out.reserve(src.size());
    for (std::size_t i = 0; i < src.size();) {
        if (src.compare(i, 2, "//") == 0) {
            i = src.find('\n', i);
            if (i == std::string::npos) break;
            continue;
        }
        if (src.compare(i, 2, "/*") == 0) {
            const auto end = src.find("*/", i + 2);
            i = end == std::string::npos ? src.size() : end + 2;
            out += ' ';
            continue;
        }
        out += src[i++];
    }
    return out;
}

inline bool isWordChar(char c) {
    return std::isalnum((unsigned char) c) || c == '_';
}

inline std::size_t spaceBefore(const std::string& code, std::size_t end) {
    std::size_t i = end;
    while (i > 0 && std::isspace((unsigned char) code[i - 1])) --i;
    return i;
}

template <typename Test>
bool anyWholeWord(const std::string& code, const std::string& name, Test test) {
    if (name.empty()) return false;
    for (auto at = code.find(name); at != std::string::npos; at = code.find(name, at + 1)) {
        const auto end = at + name.size();
        if ((at > 0 && isWordChar(code[at - 1])) || (end < code.size() && isWordChar(code[end]))) continue;
        if (test(at, end)) return true;
    }
    return false;
}

inline bool afterDefine(const std::string& code, std::size_t at) {
    const auto gap = spaceBefore(code, at);
    return gap < at && gap >= 7 && code.compare(gap - 7, 7, "#define") == 0;
}

inline bool definesName(const std::string& code, const std::string& name) {
    return anyWholeWord(code, name, [&code](std::size_t at, std::size_t) { return afterDefine(code, at); });
}

inline std::string firstWordAfter(const std::string& line, const std::string& directive) {
    std::istringstream in(line.substr(line.find(directive) + directive.size()));
    std::string word;
    in >> word;
    return word;
}

inline std::string activeCode(const std::string& src) {
    const auto code = withoutComments(src);
    std::istringstream lines(code);
    std::string line, out;
    std::vector<bool> live{true};
    while (std::getline(lines, line)) {
        const auto at = line.find_first_not_of(" \t");
        const std::string t = at == std::string::npos ? std::string() : line.substr(at);
        if (t.rfind("#ifdef", 0) == 0 || t.rfind("#ifndef", 0) == 0) {
            const bool negated = t.rfind("#ifndef", 0) == 0;
            const auto name = firstWordAfter(t, negated ? "#ifndef" : "#ifdef");
            const bool known = definesName(code, name);
            live.push_back(live.back() && (negated ? !known : known));
            continue;
        }
        if (t.rfind("#if", 0) == 0) {
            live.push_back(live.back() && firstWordAfter(t, "#if") != "0");
            continue;
        }
        if (t.rfind("#else", 0) == 0 && live.size() > 1) {
            const bool outer = live[live.size() - 2];
            live.back() = outer && !live.back();
            continue;
        }
        if (t.rfind("#endif", 0) == 0 && live.size() > 1) {
            live.pop_back();
            continue;
        }
        if (live.back()) out += line + "\n";
    }
    return out;
}

inline std::string typeWords() {
    return "(?:float|int|uint|bool|[iub]?vec[234]|mat[234](?:x[234])?|sampler2D|sampler2DRect|sampler1D|sampler3D)";
}

inline int swizzleWidth(const std::string& src, const std::string& name) {
    const auto code = activeCode(src);
    const std::regex swizzle("\\b" + name + "\\.([xyzwrgba]{1,4})\\b");
    int widest = 0;
    for (std::sregex_iterator it(code.begin(), code.end(), swizzle), end; it != end; ++it)
        for (const char c : (*it)[1].str()) {
            const int at = c == 'x' || c == 'r' ? 1 : c == 'y' || c == 'g' ? 2 : c == 'z' || c == 'b' ? 3 : 4;
            if (at > widest) widest = at;
        }
    return widest <= 1 ? (widest == 1 ? 2 : 0) : widest;
}

inline int assignedWidth(const std::string& src, const std::string& name) {
    const auto code = activeCode(src);
    const std::regex taken("\\b[iu]?vec([234])\\s+\\w+\\s*=\\s*" + name + "\\s*;");
    std::smatch m;
    return std::regex_search(code, m, taken) ? m[1].str()[0] - '0' : 0;
}

inline bool isTypeWord(const std::string& word) {
    static const std::regex types(typeWords());
    return std::regex_match(word, types);
}

inline std::string wordBefore(const std::string& code, std::size_t end) {
    std::size_t i = end;
    while (i > 0 && std::isspace((unsigned char) code[i - 1])) --i;
    const std::size_t stop = i;
    while (i > 0 && (std::isalnum((unsigned char) code[i - 1]) || code[i - 1] == '_')) --i;
    return code.substr(i, stop - i);
}

inline bool endsListedName(const std::string& code, std::size_t end) {
    auto k = end;
    while (k < code.size() && std::isspace((unsigned char) code[k])) ++k;
    return k < code.size() && (code[k] == ';' || (code[k] == '=' && k + 1 < code.size() && code[k + 1] != '='));
}

inline bool declaredIn(const std::string& code, const std::string& name) {
    return anyWholeWord(code, name, [&code](std::size_t at, std::size_t end) {
        const auto gap = spaceBefore(code, at);
        if (gap < at && isTypeWord(wordBefore(code, gap))) return true;
        if (gap > 0 && code[gap - 1] == ',' && endsListedName(code, end)) return true;
        return afterDefine(code, at);
    });
}

inline bool declaresName(const std::string& src, const std::string& name) {
    return declaredIn(activeCode(src), name);
}

inline std::string statementType(const std::string& code, std::size_t comma) {
    int depth = 0;
    std::size_t i = comma;
    while (i > 0) {
        const char c = code[i - 1];
        if (c == ')' || c == ']') ++depth;
        else if (c == '(' || c == '[') {
            if (depth == 0) return {};
            --depth;
        } else if (depth == 0 && (c == ';' || c == '{' || c == '}')) break;
        --i;
    }
    std::istringstream lines(code.substr(i, comma - i));
    std::string line, statement;
    while (std::getline(lines, line))
        if (const auto t = line.find_first_not_of(" \t"); t == std::string::npos || line[t] != '#') statement += line + " ";
    std::istringstream words(statement);
    std::string word;
    while (words >> word) {
        if (word == "const" || word == "uniform" || word == "highp" || word == "mediump" || word == "lowp") continue;
        const auto cut = word.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789");
        return isTypeWord(word.substr(0, cut)) ? word.substr(0, cut) : std::string();
    }
    return {};
}

inline std::string typeDeclaredAnywhere(const std::string& src, const std::string& name) {
    const auto code = withoutComments(src);
    const std::regex use("\\b" + name + "\\s*(?:=[^=]|;|,)");
    for (std::sregex_iterator it(code.begin(), code.end(), use), end; it != end; ++it) {
        const auto at = (std::size_t) it->position(0);
        const auto before = wordBefore(code, at);
        if (isTypeWord(before)) return before;
        std::size_t i = at;
        while (i > 0 && std::isspace((unsigned char) code[i - 1])) --i;
        if (i > 0 && code[i - 1] == ',')
            if (auto type = statementType(code, i - 1); !type.empty()) return type;
    }
    return {};
}

inline int usedWidth(const std::string& src, const std::string& name) {
    const int w = std::max(swizzleWidth(src, name), assignedWidth(src, name));
    return w > 1 ? w : 1;
}

}

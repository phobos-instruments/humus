// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cmath>
#include <initializer_list>
#include <optional>
#include <string>
#include <utility>

#include <juce_core/juce_core.h>

#include "core/app/AppPaths.h"
#include "core/browser/SharedFiles.h"
#include "core/json/Json.h"

namespace hum::toolinput {

inline std::optional<double> number(const juce::var& in, const char* key) {
    if (!in.hasProperty(key)) return std::nullopt;
    const auto& v = in[key];
    if (v.isInt() || v.isInt64() || v.isDouble()) return std::isfinite((double) v) ? std::optional<double>((double) v) : std::nullopt;
    if (v.isString() && v.toString().trim().containsOnly("0123456789.-+eE") && v.toString().isNotEmpty())
        return v.toString().getDoubleValue();
    return std::nullopt;
}

inline std::string text(const juce::var& in, const char* key) { return in[key].toString().toStdString(); }

inline juce::String wrong(const char* key, const juce::String& expected) {
    return "error: `" + juce::String(key) + "` " + expected;
}

inline juce::var object(std::initializer_list<std::pair<const char*, juce::var>> props) {
    auto* o = new juce::DynamicObject();
    for (const auto& [key, value] : props) o->setProperty(key, value);
    return juce::var(o);
}

inline double rounded(double value) { return std::round(value * 1000.0) / 1000.0; }

inline constexpr int kAnswerDecimals = 6;
inline constexpr double kLargestWhole = 9.0e15;

inline juce::var compacted(const juce::var& v) {
    if (v.isDouble()) {
        const double d = (double) v;
        return std::isfinite(d) && d == std::trunc(d) && std::abs(d) < kLargestWhole ? juce::var((juce::int64) d) : v;
    }
    if (const auto* list = v.getArray()) {
        juce::Array<juce::var> out;
        for (const auto& item : *list) out.add(compacted(item));
        return out;
    }
    if (const auto* o = v.getDynamicObject()) {
        auto* copy = new juce::DynamicObject();
        for (const auto& p : o->getProperties()) copy->setProperty(p.name, compacted(p.value));
        return juce::var(copy);
    }
    return v;
}

inline juce::String jsonText(const juce::var& answer) {
    return juce::JSON::toString(compacted(answer), juce::JSON::FormatOptions{}
                                            .withSpacing(juce::JSON::Spacing::none)
                                            .withMaxDecimalPlaces(kAnswerDecimals));
}

inline juce::String outsideShared(const char* key) {
    return wrong(key, "is outside the folders the person shares with Humus: the Library, Patches, Recordings and "
                      "Presets, the folders they added to the Library, their collections, this patch's project folder "
                      "and the files its boxes already use. Look in them with find_files, or ask the person for "
                      "another folder with request_folder");
}

inline std::optional<std::string> sharedFile(const juce::String& path, const char* key,
                                             const browser::SharedPlaces& shared, const juce::String& what,
                                             juce::String& error) {
    if (path.isEmpty()) error = wrong(key, "must be the absolute path of " + what);
    else if (!juce::File::isAbsolutePath(path)) error = wrong(key, "must be an absolute path, not a relative one");
    else if (const auto full = pathOf(juce::File(path)); !browser::shares(shared, full)) error = outsideShared(key);
    else if (!fileAt(full).existsAsFile()) error = wrong(key, "names no file on this computer");
    else return full;
    return std::nullopt;
}

inline std::optional<std::string> soundFile(const juce::var& in, const char* key,
                                            const browser::SharedPlaces& shared, juce::String& error) {
    return sharedFile(in[key].toString(), key, shared, "a sound file", error);
}

inline juce::String fileName(const std::string& path) { return fileAt(path).getFileName(); }

inline juce::String alsoSaid(const std::string& said) { return said.empty() ? juce::String() : "; " + juce::String(said); }

inline juce::var asVar(const json::Value& v) { return juce::JSON::parse(juce::String(json::write(v))); }

inline json::Value fromVar(const juce::var& v) {
    if (v.isBool()) return json::Value::fromBool((bool) v);
    if (v.isInt() || v.isInt64()) return json::Value::fromInt((juce::int64) v);
    if (v.isDouble()) return json::Value::fromDouble((double) v);
    if (v.isString()) return json::Value::fromString(v.toString().toStdString());
    if (const auto* items = v.getArray()) {
        json::Value::Items out;
        for (const auto& item : *items) out.push_back(fromVar(item));
        return json::Value::fromItems(std::move(out));
    }
    if (const auto* object = v.getDynamicObject()) {
        json::Value::Members out;
        for (const auto& p : object->getProperties()) out.emplace_back(p.name.toString().toStdString(), fromVar(p.value));
        return json::Value::fromMembers(std::move(out));
    }
    return {};
}

inline juce::String problemAt(const std::string& problem) {
    if (problem.rfind("$.", 0) == 0) return juce::String(problem.substr(2));
    if (problem.rfind("$", 0) == 0) return "input" + juce::String(problem.substr(1));
    return juce::String(problem);
}

}

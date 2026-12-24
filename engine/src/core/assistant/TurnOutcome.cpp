// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/TurnOutcome.h"

#include <cmath>
#include <cstddef>
#include <map>
#include <string>

#include "core/api/HumusApi.h"

namespace hum::harness {

namespace {

constexpr double kWhole = 1.0e-9;

std::string field(const json::Value& in, const char* key) {
    const auto& v = in[key];
    if (v.isString()) return v.text();
    if (v.isNumber()) return std::abs(v.number() - std::round(v.number())) < kWhole ? std::to_string(std::llround(v.number())) : json::numberText(v.number());
    if (v.isBool()) return v.truthy() ? "on" : "off";
    return {};
}

std::string quotedName(const std::string& result) {
    const auto open = result.find('\'');
    if (open == std::string::npos) return {};
    const auto close = result.find('\'', open + 1);
    return close == std::string::npos ? std::string() : result.substr(open + 1, close - open - 1);
}

const std::map<std::string, ChangeKind>& kinds() {
    static const std::map<std::string, ChangeKind> all{
        {"add", ChangeKind::Added},          {"remove", ChangeKind::Removed},        {"rename", ChangeKind::Renamed},
        {"replace", ChangeKind::Replaced},   {"resize", ChangeKind::Resized},        {"connect", ChangeKind::Connected},
        {"disconnect", ChangeKind::Disconnected}, {"set_param", ChangeKind::Set},    {"set_param_text", ChangeKind::Set},
        {"set_tempo", ChangeKind::Tempo},    {"write_notes", ChangeKind::Notes},     {"remove_clips", ChangeKind::Notes},
        {"set_steps", ChangeKind::Steps},    {"set_step_length", ChangeKind::Steps}, {"add_to_mix", ChangeKind::Mixed},
        {"automix", ChangeKind::Balanced},   {"load_preset", ChangeKind::Preset},    {"mute", ChangeKind::Muted},
        {"solo", ChangeKind::Muted},         {"automate", ChangeKind::Automation},   {"clear_automation", ChangeKind::Automation},
        {"switch_automation", ChangeKind::Automation}, {"set_song", ChangeKind::Song}, {"insert_bars", ChangeKind::Song},
        {"auto_arrange", ChangeKind::Song}};
    return all;
}

Change changeOf(const Step& s) {
    const auto found = kinds().find(s.tool);
    Change c{found == kinds().end() ? ChangeKind::Other : found->second, field(s.input, "name"), {}, {}};
    switch (c.kind) {
        case ChangeKind::Added: {
            const auto real = quotedName(s.result);
            c.box = real.empty() ? field(s.input, "class") : real;
            c.other = field(s.input, "class");
            break;
        }
        case ChangeKind::Renamed: c.other = field(s.input, "new_name"); break;
        case ChangeKind::Replaced: c.other = field(s.input, "class"); break;
        case ChangeKind::Connected:
        case ChangeKind::Disconnected:
            c.box = field(s.input, "src");
            c.other = field(s.input, "dst");
            break;
        case ChangeKind::Set:
            c.other = field(s.input, "param");
            c.detail = s.tool == "set_param" ? field(s.input, "value") : std::string();
            break;
        case ChangeKind::Tempo: c.detail = field(s.input, "bpm"); break;
        case ChangeKind::Preset: c.other = field(s.input, "preset"); break;
        case ChangeKind::Muted: c.detail = s.tool; break;
        case ChangeKind::Other: c.detail = s.tool; break;
        default: break;
    }
    return c;
}

std::string englishOf(const Change& c) {
    switch (c.kind) {
        case ChangeKind::Added: return "added " + c.box;
        case ChangeKind::Removed: return "removed " + c.box;
        case ChangeKind::Renamed: return "renamed " + c.box + " to " + c.other;
        case ChangeKind::Replaced: return "turned " + c.box + " into a " + c.other;
        case ChangeKind::Resized: return "resized " + c.box;
        case ChangeKind::Connected: return "connected " + c.box + " to " + c.other;
        case ChangeKind::Disconnected: return "disconnected " + c.box + " from " + c.other;
        case ChangeKind::Set: return "set " + c.box + " " + c.other + (c.detail.empty() ? std::string() : " to " + c.detail);
        case ChangeKind::Tempo: return "set the tempo to " + c.detail + " BPM";
        case ChangeKind::Notes: return "wrote notes for " + c.box;
        case ChangeKind::Steps: return "wrote steps for " + c.box;
        case ChangeKind::Mixed: return "put " + c.box + " in the mix";
        case ChangeKind::Balanced: return "balanced the mix";
        case ChangeKind::Preset: return "loaded " + c.other + " on " + c.box;
        case ChangeKind::Muted: return c.detail + " on " + c.box;
        case ChangeKind::Automation: return "changed the automation of " + c.box;
        case ChangeKind::Song: return "changed the song";
        case ChangeKind::Other: return "ran " + c.detail;
    }
    return {};
}

bool changesThePatch(const std::string& tool) {
    const auto& spec = api::humusApi();
    const auto* op = spec.find(tool);
    return op != nullptr && op->permission == "edit";
}

}

bool succeeded(const Step& step) { return step.result.rfind("error", 0) != 0 && !step.result.empty(); }

std::vector<Change> changesOf(const std::vector<Step>& steps) {
    std::vector<Change> out;
    for (const auto& s : steps)
        if (succeeded(s) && changesThePatch(s.tool)) out.push_back(changeOf(s));
    return out;
}

std::vector<std::string> madeOf(const std::vector<Step>& steps) {
    std::vector<std::string> out;
    for (const auto& s : steps) {
        if (!succeeded(s) || (s.tool != "run_command" && s.tool != "make_sound")) continue;
        const auto file = json::parse(s.result)["file"].text();
        if (!file.empty()) out.push_back(file.substr(file.find_last_of("/\\") + 1));
    }
    return out;
}

std::string outcomeForModel(const std::vector<Change>& changes, const std::vector<std::string>& made) {
    std::string madeText;
    for (const auto& m : made) madeText += "Made " + m + ". ";
    if (changes.empty()) return madeText + (made.empty() ? "Nothing changed." : "The patch is as it was.");
    std::string out = madeText + "Changed: ";
    for (std::size_t i = 0; i < changes.size() && i < kMostChangesNamed; ++i) out += (i == 0 ? "" : ", ") + englishOf(changes[i]);
    if (changes.size() > kMostChangesNamed) out += " and " + std::to_string(changes.size() - kMostChangesNamed) + " more";
    return out + ".";
}

}

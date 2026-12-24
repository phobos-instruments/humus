// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/NoteValues.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "gui/editor/inputs/NumberInputs.h"

namespace hum::notevalues {

namespace {

const std::vector<std::string>& units() { return input::RhythmicUnit::units(); }

juce::String nameOf(const std::string& unit) {
    static const std::map<std::string, const char*> names = {
        {"1/1", "whole note"},       {"1/2", "half note"},          {"1/4", "quarter note"},
        {"1/8", "eighth note"},      {"1/16", "sixteenth note"},    {"1/32", "thirty-second note"},
        {"1/64", "sixty-fourth note"}};
    const auto it = names.find(unit);
    return it != names.end() ? juce::String(it->second) : juce::String(unit);
}

}

juce::var options() {
    auto* o = new juce::DynamicObject();
    for (const auto& u : units()) o->setProperty(juce::String(u), nameOf(u));
    return juce::var(o);
}

bool offered(const std::string& text) { return std::find(units().begin(), units().end(), text) != units().end(); }

juce::String listed() {
    juce::String out;
    for (std::size_t i = 0; i < units().size(); ++i)
        out << (i == 0 ? "" : i + 1 == units().size() ? " or " : ", ") << juce::String(units()[i]);
    return out;
}

}

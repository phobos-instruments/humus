// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cctype>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/app/PageLanguage.h"
#include "core/packs/Categories.h"
#include "core/packs/PackRegistry.h"
#include "gui/common/CategoryText.h"
#include "gui/common/Localisation.h"

namespace hum {

inline std::string genericHelpClass(const std::string& c) {
    if (c.size() < 2) return {};
    if (std::isdigit((unsigned char) c.back()) && !std::isdigit((unsigned char) c.front())) {
        size_t e = c.size();
        while (e > 0 && std::isdigit((unsigned char) c[e - 1])) --e;
        if (e > 1) return c.substr(0, e);
    }
    if (c.rfind("Midi", 0) == 0) {
        size_t i = 4;
        while (i < c.size() && std::isdigit((unsigned char) c[i])) ++i;
        if (i > 4 && i < c.size() && std::isupper((unsigned char) c[i]))
            return "Midi" + c.substr(i);
    }
    if (std::isdigit((unsigned char) c.front())) {
        size_t i = 0;
        while (i < c.size() && std::isdigit((unsigned char) c[i])) ++i;
        if (i + 1 < c.size() && c[i] == 'x' && std::isdigit((unsigned char) c[i + 1])) {
            ++i;
            while (i < c.size() && std::isdigit((unsigned char) c[i])) ++i;
        }
        const std::string base = c.substr(i);
        if (base.size() >= 2 && std::isupper((unsigned char) base[0])) return base;
        return {};
    }
    const char p = c.front();
    if (p != 'S' && p != 'M' && p != 'P') return {};
    size_t i = 1;
    while (i < c.size() && std::isdigit((unsigned char) c[i])) ++i;
    const std::string base = c.substr(i);
    if (base.size() < 2 || base == c) return {};
    if (!std::isupper((unsigned char) base[0])) return {};
    return base;
}

inline std::string renamedHelpClass(const std::string& c) {
    static constexpr std::pair<const char*, const char*> kRenames[] = {
        {"PodInlet", "PodIn"},         {"PodOutlet", "PodOut"},
        {"SPodInlet", "PodIn"},        {"SPodOutlet", "PodOut"},
        {"PodMidiInlet", "PodIn"},     {"PodMidiOutlet", "PodOut"},
        {"PodMidiIn", "PodIn"},        {"PodMidiOut", "PodOut"},
        {"PodControlIn", "PodIn"},     {"PodControlOut", "PodOut"},
        {"PodVideoIn", "PodIn"},       {"PodVideoOut", "PodOut"},
        {"SPodIn", "PodIn"},           {"SPodOut", "PodOut"},
        {"AuxIn", "AudioIn"},          {"AuxOut", "AudioOut"},
    };
    for (const auto& [oldName, newName] : kRenames)
        if (c == oldName) return newName;
    return {};
}

inline std::vector<std::string> helpCandidateNames(const std::string& displayClass) {
    std::vector<std::string> names{displayClass};
    if (const auto g = genericHelpClass(displayClass); !g.empty()) {
        if (std::isdigit((unsigned char) displayClass.front())) names.push_back("Multi" + g);
        names.push_back(g);
    }
    if (const auto* manifest = PackRegistry::instance().classManifest(displayClass))
        if (!manifest->help.empty() && manifest->help != displayClass) names.push_back(manifest->help);
    for (size_t i = 0; i < names.size(); ++i)
        if (const auto r = renamedHelpClass(names[i]); !r.empty()) {
            bool have = false;
            for (const auto& n : names) have = have || n == r;
            if (!have) names.insert(names.begin() + (long) i + 1, r);
        }
    return names;
}

struct HelpDoc {
    juce::String text;
    std::string docClass;
    bool translated = false;
};

inline HelpDoc loadOrganismDoc(const std::string& displayClass, bool englishOnly = false) {
    const auto* pack = PackRegistry::instance().packOf(displayClass);
    const std::vector<std::string> names = helpCandidateNames(displayClass);
    for (const auto& n : names)
        if (!pack) pack = PackRegistry::instance().packOf(n);
    if (!pack)
        for (const auto& p : PackRegistry::instance().packs())
            if (p.manifest.id == "core") { pack = &p; break; }
    if (pack == nullptr) return {};
    const juce::File root(juce::String(pack->dir));
    for (const auto& n : names)
        for (const auto& file : englishOnly ? std::vector<std::string>{"help/" + n + ".md"} : pageCandidates("help/" + n + ".md")) {
            const auto f = root.getChildFile(juce::String(file));
            if (!f.existsAsFile()) continue;
            const auto page = withoutFrontMatter(f.loadFileAsString().toStdString());
            if (auto t = juce::String(page).trim(); t.isNotEmpty())
                return {t, n, file.rfind("translations/", 0) == 0};
        }
    return {};
}

inline juce::String loadOrganismHelp(const std::string& displayClass) {
    const auto page = loadOrganismDoc(displayClass);
    if (page.text.isNotEmpty()) return page.text;
    return tr("help.no-help-available", "No help is available for {name}.", {{"name", juce::String(displayClass)}});
}

inline std::string helpDocClass(const std::string& displayClass) {
    const auto page = loadOrganismDoc(displayClass);
    return page.docClass;
}

inline juce::String helpFamilyLabel(const std::string& displayClass) {
    return familyText(familyOf(displayClass));
}

inline std::map<std::string, std::string>
helpIndexRows(const std::vector<std::string>& displays, const std::vector<std::string>& docs) {
    std::map<std::string, std::string> chosen;
    for (size_t i = 0; i < displays.size() && i < docs.size(); ++i) {
        if (docs[i].empty()) continue;
        auto it = chosen.find(docs[i]);
        if (it == chosen.end()) chosen.emplace(docs[i], displays[i]);
        else if (it->second != docs[i] && displays[i] == docs[i]) it->second = displays[i];
    }
    std::map<std::string, std::string> rowOf;
    for (size_t i = 0; i < displays.size() && i < docs.size(); ++i) {
        const auto it = docs[i].empty() ? chosen.end() : chosen.find(docs[i]);
        rowOf[displays[i]] = it == chosen.end() ? displays[i] : it->second;
    }
    return rowOf;
}

inline std::string helpSubtitle(const HelpDoc& page, const std::string& displayClass) {
    if (!page.docClass.empty())
        if (const auto* m = PackRegistry::instance().classManifest(page.docClass))
            if (!m->category.empty()) return m->category;
    return categoryOf(displayClass);
}

}

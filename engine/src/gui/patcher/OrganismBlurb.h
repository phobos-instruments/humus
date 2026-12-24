// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <map>
#include <string>
#include <utility>

#include <juce_core/juce_core.h>

#include "core/packs/ClassString.h"
#include "core/packs/PackRegistry.h"
#include "core/app/PageLanguage.h"
#include "core/app/PickerModel.h"
#include "gui/help/HelpDocs.h"
#include "gui/help/HelpMarkdown.h"

namespace hum {

inline constexpr int kBlurbMaxChars = 140;

inline std::map<std::pair<std::string, std::string>, juce::String>& organismBlurbCache() {
    static std::map<std::pair<std::string, std::string>, juce::String> cache;
    return cache;
}

inline bool organismBlurbKnown(const std::string& cls) {
    return organismBlurbCache().count(std::make_pair(cls, pageLanguage())) > 0;
}

inline juce::String organismBlurb(const std::string& cls) {
    auto& cache = organismBlurbCache();
    const auto key = std::make_pair(cls, pageLanguage());
    if (const auto it = cache.find(key); it != cache.end()) return it->second;
    juce::String out;
    const auto display = parseClassString(cls).display;
    if (const auto* m = PackRegistry::instance().classManifest(display); m && !m->blurb.empty())
        out = trKey("organism." + display + ".blurb", juce::String::fromUTF8(m->blurb.c_str()));
    if (out.isEmpty()) {
        if (const auto lead = help_detail::firstParagraph(loadOrganismDoc(display).text); lead.isNotEmpty())
            out = juce::String::fromUTF8(picker::firstSentence(help_detail::withoutLinks(lead).toStdString()).c_str());
    }
    if (out.length() > kBlurbMaxChars)
        out = out.substring(0, kBlurbMaxChars).upToLastOccurrenceOf(" ", false, false)
            + juce::String::fromUTF8("\xe2\x80\xa6");
    cache[key] = out;
    return out;
}

inline std::string englishOrganismBlurb(const std::string& cls) {
    static std::map<std::string, std::string> cache;
    if (const auto it = cache.find(cls); it != cache.end()) return it->second;
    std::string out;
    const auto display = parseClassString(cls).display;
    if (const auto* m = PackRegistry::instance().classManifest(display); m && !m->blurb.empty()) out = m->blurb;
    else if (const auto lead = help_detail::firstParagraph(loadOrganismDoc(display, true).text); lead.isNotEmpty())
        out = picker::firstSentence(help_detail::withoutLinks(lead).toStdString());
    cache[cls] = out;
    return out;
}

}

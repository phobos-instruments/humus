// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/app/OrganismFavourites.h"
#include "core/packs/Categories.h"
#include "gui/app/AppSettings.h"
#include "gui/common/CategoryText.h"
#include "gui/common/Localisation.h"
#include "gui/patcher/ClassPickerMenu.h"
#include "gui/style/HeartShape.h"

namespace hum::favourites {

inline constexpr const char* kSetting = "organisms.favourites";

inline std::vector<std::string> stored() {
    return parse(AppSettings::instance().getString(kSetting).toStdString());
}

inline void store(const std::vector<std::string>& classes) {
    AppSettings::instance().set(kSetting, juce::String(join(classes)));
}

inline bool isFavourite(const std::string& cls) {
    const auto all = stored();
    return std::find(all.begin(), all.end(), cls) != all.end();
}

inline void setFavourite(const std::string& cls, bool on) { store(with(stored(), cls, on)); }

inline std::vector<std::string> offeredClasses() {
    std::vector<std::string> out;
    for (const auto& origin : classPickerGroups())
        for (const auto& group : origin.second)
            out.insert(out.end(), group.second.begin(), group.second.end());
    return out;
}

inline std::string offeredClassFor(const std::string& cls) {
    if (cls.empty()) return {};
    const auto all = offeredClasses();
    if (std::find(all.begin(), all.end(), cls) != all.end()) return cls;
    const auto canonical = canonicalClass(cls);
    const auto same = std::find_if(all.begin(), all.end(), [&](const std::string& c) { return canonicalClass(c) == canonical; });
    return same != all.end() ? *same : std::string();
}

inline std::string groupOf(const std::string& cls) {
    const auto segments = categorySegments(categoryOf(cls));
    return segments.empty() ? std::string() : segments.front();
}

inline std::vector<std::string> addSubmenu(juce::PopupMenu& menu, int firstId) {
    const auto list = shown(stored(), offeredClasses());
    if (list.empty()) return {};
    juce::PopupMenu inner;
    std::vector<std::string> order;
    const auto addOne = [&](juce::PopupMenu& into, const Shown& s) {
        into.addItem(firstId + (int) order.size(), juce::String::fromUTF8(s.label.c_str()));
        order.push_back(s.cls);
    };
    if (list.size() <= kListedMost) {
        for (const auto& s : list) addOne(inner, s);
    } else {
        for (const auto& group : byCategory(list, groupOf)) {
            juce::PopupMenu members;
            for (const auto& s : group.members) addOne(members, s);
            inner.addSubMenu(group.category.empty() ? tr("favourites.other", "Other") : categoryText(group.category), members);
        }
    }
    menu.addSubMenu(tr("favourites.menu", "Favourites"), inner, true, heartDrawable(true));
    return order;
}

inline std::string pickedFrom(const std::vector<std::string>& order, int firstId, int chosen) {
    const int i = chosen - firstId;
    return i >= 0 && i < (int) order.size() ? order[(size_t) i] : std::string();
}

inline juce::PopupMenu::Item toggleItem(int id, const std::string& cls) {
    const bool on = isFavourite(cls);
    juce::PopupMenu::Item item(on ? tr("favourites.remove", "Remove from Favourites")
                                  : tr("favourites.add", "Add to Favourites"));
    item.itemID = id;
    return item;
}

}

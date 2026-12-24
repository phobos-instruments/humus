// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/CommandMenus.h"

#include <algorithm>
#include <utility>

namespace hum::integrations {

namespace {

const std::vector<std::string>& offeredBy(const MenuPlace& place, const std::string& key, std::vector<std::string>& one) {
    if (key == "slot") return place.slots;
    if (key == "role") return place.roles;
    if (key == "param") return place.params;
    if (key == "action") return place.actions;
    one = {place.cls};
    return one;
}

bool anyOf(const std::vector<std::string>& wanted, const std::vector<std::string>& offered) {
    return std::any_of(wanted.begin(), wanted.end(), [&offered](const std::string& w) {
        return std::find(offered.begin(), offered.end(), w) != offered.end();
    });
}

}

bool menuMatches(const MenuSpec& menu, const MenuPlace& place) {
    if (menu.on != place.on) return false;
    for (const auto& [key, wanted] : menu.when) {
        std::vector<std::string> one;
        if (!anyOf(wanted, offeredBy(place, key, one))) return false;
    }
    return true;
}

std::vector<MenuEntry> entriesAt(const std::vector<Contributor>& contributors, const MenuPlace& place) {
    std::vector<MenuEntry> out;
    for (const auto& c : contributors)
        for (const auto& menu : c.contributes.menus)
            if (const auto* command = c.contributes.command(menu.command); command != nullptr && menuMatches(menu, place))
                out.push_back({c.integration, c.name, menu.group, *command});
    std::stable_sort(out.begin(), out.end(), [](const MenuEntry& a, const MenuEntry& b) {
        return a.integrationName != b.integrationName ? a.integrationName < b.integrationName : a.command.title < b.command.title;
    });
    return out;
}

CommandMenus& CommandMenus::instance() {
    static CommandMenus menus;
    return menus;
}

void CommandMenus::set(std::vector<Contributor> contributors) {
    const std::lock_guard<std::mutex> l(lock_);
    contributors_ = std::move(contributors);
}

std::vector<MenuEntry> CommandMenus::at(const MenuPlace& place) const {
    const std::lock_guard<std::mutex> l(lock_);
    return entriesAt(contributors_, place);
}

std::vector<Contributor> CommandMenus::contributors() const {
    const std::lock_guard<std::mutex> l(lock_);
    return contributors_;
}

bool CommandMenus::any() const {
    const std::lock_guard<std::mutex> l(lock_);
    return !contributors_.empty();
}

}

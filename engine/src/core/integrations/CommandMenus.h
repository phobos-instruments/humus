// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <mutex>
#include <string>
#include <vector>

#include "core/integrations/Contributes.h"

namespace hum::integrations {

struct Contributor {
    std::string integration;
    std::string name;
    Contributes contributes;
};

struct MenuPlace {
    std::string on;
    std::vector<std::string> slots;
    std::string cls;
    std::vector<std::string> roles;
    std::vector<std::string> params;
    std::vector<std::string> actions;
};

struct MenuEntry {
    std::string integration;
    std::string integrationName;
    std::string group;
    CommandSpec command;
};

bool menuMatches(const MenuSpec& menu, const MenuPlace& place);
std::vector<MenuEntry> entriesAt(const std::vector<Contributor>& contributors, const MenuPlace& place);

class CommandMenus {
public:
    static CommandMenus& instance();

    void set(std::vector<Contributor> contributors);
    std::vector<MenuEntry> at(const MenuPlace& place) const;
    std::vector<Contributor> contributors() const;
    bool any() const;

private:
    mutable std::mutex lock_;
    std::vector<Contributor> contributors_;
};

}

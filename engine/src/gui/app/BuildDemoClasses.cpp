// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/BuildDemoClasses.h"

#include "core/packs/Categories.h"
#include "core/packs/ClassString.h"
#include "core/packs/Roles.h"
#include "gui/patcher/ClassPickerMenu.h"
#include "gui/patcher/PickerSeat.h"
#include "hum/Registry.h"

namespace hum::builddemo {

namespace {

bool known(const std::string& cls) { return Registry::instance().isKnown(cls); }

std::vector<sizes::Pick> sizesOf(const std::string& cls) {
    std::vector<sizes::Pick> picks;
    for (const auto& choice : sizes::choicesFor(cls, known)) picks.push_back({choice.name, choice.current});
    return picks;
}

std::string stem(const std::string& cls) {
    const auto canon = canonicalClass(parseClassString(cls).display);
    return canon.substr(0, canon.find_last_not_of("0123456789") + 1);
}

}

bool reachesBySize(const std::string& pickerClass, const std::string& savedClass) {
    if (!sizes::asksOnAdd(sizes::choicesFor(pickerClass, known))) return false;
    const auto outcome = sizes::withSizes(pickerClass, sizesOf(savedClass), known);
    return !outcome.cls.empty() && canonicalClass(outcome.cls) == canonicalClass(savedClass);
}

std::vector<sizes::Pick> changedSizes(const std::string& pickerClass, const std::string& savedClass) {
    const auto from = sizesOf(pickerClass);
    std::vector<sizes::Pick> changed;
    for (const auto& pick : sizesOf(savedClass)) {
        bool same = false;
        for (const auto& f : from) same = same || (f.name == pick.name && f.option == pick.option);
        if (!same) changed.push_back(pick);
    }
    return changed;
}

std::string pickerClassFor(const std::string& savedClass) {
    std::string sized, family;
    for (const auto& origin : classPickerGroups())
        for (const auto& group : origin.second)
            for (const auto& cls : group.second) {
                if (DrivablePicker::sameClass(cls, savedClass)) return cls;
                if (sized.empty() && reachesBySize(cls, savedClass)) sized = cls;
                if (family.empty() && stem(cls) == stem(savedClass)) family = cls;
            }
    if (!sized.empty()) return sized;
    return family.empty() ? savedClass : family;
}

bool isOutboard(const std::string& savedClass) {
    if (canonicalClass(savedClass) == canonicalClass(classWithRole(role::kMasterOut))) return true;
    auto category = categoryOf(parseClassString(pickerClassFor(savedClass)).display);
    if (category.empty()) category = categoryOf(savedClass);
    const auto segments = categorySegments(category);
    return !segments.empty() && (segments.front() == "Mixers" || segments.front() == "Buses");
}

}

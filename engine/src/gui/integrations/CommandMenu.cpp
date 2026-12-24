// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/CommandMenu.h"

#include <cstddef>
#include <map>
#include <utility>

#include "core/integrations/CommandInput.h"
#include "core/packs/Categories.h"
#include "core/packs/PackRegistry.h"
#include "core/packs/Roles.h"
#include "gui/common/Localisation.h"
#include "gui/host/BrickHost.h"
#include "gui/integrations/CommandPrompt.h"

namespace hum::integrations {

namespace {

void describeBox(BrickHost& host, const std::string& organism, MenuPlace& place) {
    const auto* cm = host.model().byName(organism);
    if (cm == nullptr) return;
    place.cls = canonicalClass(cm->classRaw);
    for (const auto& contract : roleContracts())
        if (classHasRole(cm->classRaw, contract.role)) place.roles.emplace_back(contract.role);
    for (const auto& p : cm->properties) place.params.push_back(p.name);
    if (const auto* manifest = PackRegistry::instance().classManifest(place.cls))
        for (const auto& a : manifest->actions) place.actions.push_back(a.name);
}

CommandOffer offerAt(BrickHost& host, MenuPlace place, CommandTarget target) {
    if (host.commandCalls() == nullptr || !CommandMenus::instance().any()) return {};
    return {CommandMenus::instance().at(place), std::move(target)};
}

juce::String itemText(const CommandSpec& c) { return juce::String(c.title) + (asksForInput(c.input) ? "..." : ""); }

}

CommandOffer slotCommandOffer(BrickHost& host, const std::string& organism, const std::string& param,
                              const std::vector<std::string>& slots) {
    MenuPlace place;
    place.on = kOnSlot;
    place.slots = slots;
    describeBox(host, organism, place);
    return offerAt(host, std::move(place), {kOnSlot, organism, param, slots.empty() ? std::string() : slots.front()});
}

CommandOffer boxCommandOffer(BrickHost& host, const std::string& organism) {
    MenuPlace place;
    place.on = kOnBox;
    describeBox(host, organism, place);
    return offerAt(host, std::move(place), {kOnBox, organism, {}, {}});
}

CommandOffer canvasCommandOffer(BrickHost& host) {
    MenuPlace place;
    place.on = kOnCanvas;
    return offerAt(host, std::move(place), {kOnCanvas, {}, {}, {}});
}

void addCommandItems(juce::PopupMenu& menu, const CommandOffer& offer, int firstId) {
    if (!offer.any()) return;
    juce::PopupMenu generate;
    std::map<std::string, juce::PopupMenu> generators, others;
    std::map<std::string, std::string> names;
    for (int i = 0; i < (int) offer.entries.size() && i < kMostCommandItems; ++i) {
        const auto& e = offer.entries[(std::size_t) i];
        names[e.integration] = e.integrationName;
        auto& into = e.group == kGenerateGroup ? generators[e.integration] : others[e.integration];
        into.addItem(firstId + i, itemText(e.command));
    }
    if (menu.getNumItems() > 0) menu.addSeparator();
    if (!generators.empty()) {
        for (auto& [id, sub] : generators) generate.addSubMenu(juce::String(names[id]), sub);
        menu.addSubMenu(tr("command-menu.generate", "Generate with AI"), generate);
    }
    for (auto& [id, sub] : others) menu.addSubMenu(juce::String(names[id]), sub);
}

bool runCommandItem(BrickHost& host, const CommandOffer& offer, int chosen, int firstId, juce::Rectangle<int> anchor) {
    const int index = chosen - firstId;
    if (index < 0 || index >= (int) offer.entries.size() || index >= kMostCommandItems) return false;
    const auto& entry = offer.entries[(std::size_t) index];
    if (!asksForInput(entry.command.input)) {
        if (auto* calls = host.commandCalls()) calls->run(entry, offer.target, inputDefaults(entry.command.input));
        return true;
    }
    CommandPrompt::show(anchor, entry, [&host, entry, target = offer.target](json::Value input) {
        if (auto* calls = host.commandCalls()) calls->run(entry, target, std::move(input));
    });
    return true;
}

}

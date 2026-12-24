// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/BuildDemo.h"
#include "gui/app/BuildDemoClasses.h"

#include <algorithm>

#include "core/packs/ClassString.h"
#include "gui/host/EngineHost.h"
#include "gui/patcher/PatcherCanvas.h"
#include "gui/patcher/PickerSeat.h"
#include "gui/patcher/SizePanel.h"
#include "gui/properties/PropertiesPane.h"

namespace hum {

namespace {

const juce::Point<int> kMenuFirstItem{56, 13};
constexpr double kPickerNominalMs = 150.0;
constexpr double kSizePanelNominalMs = 150.0;

bool pickInPicker(const std::string& cls) {
    auto* p = openPicker();
    return p != nullptr && p->pickClass(cls);
}

}

void BuildDemo::queuePick(const OrganismModel& target, juce::Point<int> at) {
    const auto cls = builddemo::pickerClassFor(target.classRaw);
    const auto text = juce::String(parseClassString(cls).display).toLowerCase();
    queueMove([this, at] { return std::optional<juce::Point<int>>(canvas_.screenPointOf(at)); }, 500);
    queue(480, [this, at] { canvas_.openAddMenuAt(at); });
    queueMove([this, at] { return std::optional<juce::Point<int>>(canvas_.screenPointOf(at) + kMenuFirstItem); }, 260);
    queue(200, [this, at] {
        juce::PopupMenu::dismissAllActiveMenus();
        canvas_.openPickerAt(at);
    });
    queueUntil([] { return openPicker() != nullptr; }, kPickerNominalMs);
    for (int k = 1; k <= text.length(); ++k)
        queue(95, [text, k] { if (auto* p = openPicker()) p->typeQuery(text.substring(0, k)); });
    queue(220);
    queueMove([cls]() -> std::optional<juce::Point<int>> {
        if (auto* p = openPicker())
            if (const auto r = p->resultScreenBounds(cls)) return r->getCentre();
        return std::nullopt;
    }, 340);
    queue(380, [this, cls, savedClass = target.classRaw, at] {
        before_.clear();
        for (const auto& c : host_.model().organisms) before_.push_back(c.name);
        if (hooks_.pick ? hooks_.pick(cls, at) : pickInPicker(cls)) return;
        DrivablePicker::dismissOpen();
        host_.addOrganism(savedClass, at, canvas_.scope());
    });
    if (SizePanel::offers(cls)) queueSizes(cls, target.classRaw);
    queue(300, [this, target, at] { settleNewBox(target, at); });
}

void BuildDemo::queueSizes(const std::string& pickerClass, const std::string& savedClass) {
    queueUntil([this] { return SizePanel::showing() != nullptr || !freshBox().empty(); }, kSizePanelNominalMs);
    for (const auto& pick : builddemo::changedSizes(pickerClass, savedClass)) {
        queueMove([name = pick.name]() -> std::optional<juce::Point<int>> {
            if (auto* panel = SizePanel::showing())
                if (const auto r = panel->optionScreenBounds(name)) return r->getCentre();
            return std::nullopt;
        }, 320);
        queue(260, [pick] {
            if (auto* panel = SizePanel::showing()) panel->setOption(pick.name, pick.option);
        });
    }
    queueMove([]() -> std::optional<juce::Point<int>> {
        if (auto* panel = SizePanel::showing()) return panel->createScreenBounds().getCentre();
        return std::nullopt;
    }, 320);
    queue(220, [] {
        if (auto* panel = SizePanel::showing()) panel->pressCreate();
    });
}

std::string BuildDemo::freshBox() const {
    std::string fresh;
    for (const auto& c : host_.model().organisms)
        if (std::find(before_.begin(), before_.end(), c.name) == before_.end()) fresh = c.name;
    return fresh;
}

void BuildDemo::settleNewBox(const OrganismModel& target, juce::Point<int> at) {
    if (auto* panel = SizePanel::showing()) panel->dismiss();
    auto fresh = freshBox();
    if (fresh.empty()) fresh = host_.addOrganism(target.classRaw, at, canvas_.scope());
    if (fresh.empty()) return;
    if (fresh != target.name) host_.renameOrganism(fresh, target.name);
    host_.setPosition(target.name, at);
    canvas_.select(target.name);
    props_.openFor(target.name);
    canvas_.refresh();
}

}

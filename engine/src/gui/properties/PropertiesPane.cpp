// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/style/Colours.h"
#include "gui/common/PerfLog.h"
#include "gui/properties/PropertiesPane.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "gui/app/AppSettings.h"
#include "gui/editor/Faceplate.h"
#include "gui/editor/LayoutEditor.h"
#include "gui/patcher/ClassPickerMenu.h"
#include "gui/style/LookAndFeel.h"
#include "gui/style/HandCursors.h"
#include "gui/patcher/PickerLauncher.h"
#include "gui/patcher/QuickAddPalette.h"

namespace hum {

void PropertiesPane::Surface::paint(juce::Graphics& g) {
    g.fillAll(Palette::background);
    g.setColour(Palette::border.withAlpha(alpha::muted));
    const auto c = g.getClipBounds();
    const int x0 = 16 + juce::jmax(0, (c.getX() - 16) / 32) * 32;
    const int y0 = 16 + juce::jmax(0, (c.getY() - 16) / 32) * 32;
    for (int y = y0; y < c.getBottom(); y += 32)
        for (int x = x0; x < c.getRight(); x += 32)
            g.fillRect(x, y, 2, 2);
    if (owner_.windows_.empty()) {
        g.setColour(Palette::textDim);
        g.setFont(juce::FontOptions(13.0f));
        g.drawText(tr("properties-pane.empty-hint", "Double-click an organism to edit its parameters  {dot}  right-click to add one",
                      {{"dot", juce::String::fromUTF8("\xc2\xb7")}}),
                   getLocalBounds().reduced(12), juce::Justification::centred, true);
    }
}

void PropertiesPane::Surface::mouseDown(const juce::MouseEvent& e) {
    if (!e.mods.isPopupMenu()) {
        owner_.beginBand(e.getScreenPosition(), e.mods.isShiftDown() || e.mods.isCommandDown());
        return;
    }
    if (modernMenusEnabled()) {
        const auto sp = e.getScreenPosition();
        showCreatePicker({sp.x, sp.y, 1, 1}, [owner = &owner_](const std::string& cls) {
            if (owner->onAddOrganism) owner->onAddOrganism(cls);
        });
        return;
    }
    static constexpr int kSearch = 900001;
    auto ids = std::make_shared<std::vector<std::string>>();
    juce::PopupMenu menu;
    menu.addItem(kSearch, tr("properties-pane.new-organism", "New Organism..."));
    menu.addSeparator();
    {
        juce::PopupMenu picker = classPickerMenu(0, *ids);
        for (juce::PopupMenu::MenuItemIterator it(picker); it.next();)
            menu.addItem(it.getItem());
    }
    const auto screen = e.getScreenPosition();
    menu.showMenuAsync(juce::PopupMenu::Options()
                           .withTargetScreenArea({screen.x, screen.y, 1, 1}),
                       [owner = &owner_, ids, screen](int r) {
        if (r == kSearch) {
            QuickAddPalette::show({screen.x, screen.y, 1, 1},
                                  [owner](const std::string& cls) {
                if (owner->onAddOrganism) owner->onAddOrganism(cls);
            });
            return;
        }
        if (r >= 1 && r <= (int) ids->size() && owner->onAddOrganism)
            owner->onAddOrganism((*ids)[(size_t) (r - 1)]);
    });
}

void PropertiesPane::buildModeStrip() {
    addAndMakeVisible(arrangeBtn_);
    arrangeBtn_.setTooltip(tr("properties-pane.lay-the-boxes-out-in-rows", "Lay the boxes out in rows at their own size"));
    arrangeBtn_.onClick = [this] { autoArrangeFree(); };
    addAndMakeVisible(snapBtn_);
    snapBtn_.setClickingTogglesState(true);
    snapBtn_.setTooltip(tr("properties-pane.snap-tip", "Snap boxes to the grid and keep them from overlapping"));
    snapBtn_.onClick = [this] { setSnap(snapBtn_.getToggleState()); };
    snap_ = AppSettings::instance().getInt("properties.freeSnap", 1) != 0;
    snapBtn_.setToggleState(snap_, juce::dontSendNotification);
    addAndMakeVisible(columnsBox_);
    columnsBox_.setTooltip(tr("properties-pane.columns-tip",
                              "How many columns the rack has; Auto adds one whenever each can stay at full size"));
    columnsBox_.addItem(tr("properties-pane.columns-auto", "Auto columns"), 1);
    for (int n = 1; n <= kMostColumns; ++n)
        columnsBox_.addItem(trn("properties-pane.columns", "{n} column", "{n} columns", n), n + 1);
    rackColumns_ = juce::jlimit(0, kMostColumns, AppSettings::instance().getInt("properties.rackColumns", 0));
    columnsBox_.setSelectedId(rackColumns_ + 1, juce::dontSendNotification);
    columnsBox_.onChange = [this] { setRackColumns(columnsBox_.getSelectedId() - 1); };
    modeSwitch_.setTips(tr("properties-pane.rack-mode", "Rack Mode"), tr("properties-pane.free-mode", "Free Mode"));
    modeSwitch_.onChange = [this](bool second) {
        setLayoutMode(second ? LayoutMode::Blocks : LayoutMode::Rack);
    };
    addAndMakeVisible(modeSwitch_);
    mode_ = AppSettings::instance().getInt("properties.rackMode", 1) != 0
                ? LayoutMode::Rack : LayoutMode::Blocks;
    modeSwitch_.set(mode_ == LayoutMode::Blocks);
}

void PropertiesPane::setLayoutMode(LayoutMode m) {
    mode_ = m;
    arrangeBtn_.setVisible(m == LayoutMode::Blocks);
    snapBtn_.setVisible(m == LayoutMode::Blocks);
    columnsBox_.setVisible(m == LayoutMode::Rack);
    placedFree_.clear();
    group_.clear();
    if (!selected_.empty()) group_.insert(selected_);
    showGroup();
    modeSwitch_.set(m == LayoutMode::Blocks);
    AppSettings::instance().set("properties.rackMode", m == LayoutMode::Rack ? 1 : 0);
    layoutBlocks();
}

int PropertiesPane::columnsBoxWidth() {
    const auto font = columnsBox_.getLookAndFeel().getComboBoxFont(columnsBox_);
    float widest = 0.0f;
    for (int i = 0; i < columnsBox_.getNumItems(); ++i)
        widest = juce::jmax(widest, juce::TextLayout::getStringWidth(font, columnsBox_.getItemText(i)));
    return (int) std::ceil(widest) + kComboArrowRoom;
}

void PropertiesPane::paint(juce::Graphics& g) {
    g.setColour(Palette::panelLight);
    g.fillRect(0, 0, getWidth(), kModeH);
    g.setColour(Palette::border);
    g.drawHorizontalLine(kModeH - 1, 0.0f, (float) getWidth());
}

void PropertiesPane::resized() {
    perf::Scope scope("pane.layout");
    auto a = getLocalBounds();
    auto strip = a.removeFromTop(kModeH).reduced(2, 2);
    modeSwitch_.setBounds(strip.removeFromLeft(64));
    strip.removeFromLeft(6);
    arrangeBtn_.setVisible(mode_ == LayoutMode::Blocks);
    arrangeBtn_.setBounds(strip.removeFromLeft(juce::jmax(64, arrangeBtn_.getBestWidthForHeight(strip.getHeight()))));
    strip.removeFromLeft(4);
    snapBtn_.setVisible(mode_ == LayoutMode::Blocks);
    snapBtn_.setBounds(strip.removeFromLeft(juce::jmax(52, snapBtn_.getBestWidthForHeight(strip.getHeight()))));
    columnsBox_.setVisible(mode_ == LayoutMode::Rack);
    columnsBox_.setBounds(modeSwitch_.getRight() + 6, strip.getY(), columnsBoxWidth(), strip.getHeight());
    map_.setBounds(a.removeFromRight(kMapW));
    viewArea_ = a;
    placeView();
    layoutBlocks();
}

void PropertiesPane::visitBoxes(const BoxMap::Visit& visit) const {
    for (auto& [n, w] : windows_) visit(w->getBounds(), n == selected_);
}

void PropertiesPane::placeView() {
    auto a = viewArea_;
    const bool across = surface_.getWidth() > a.getWidth();
    mapAcross_.setVisible(across);
    if (across) mapAcross_.setBounds(a.removeFromBottom(kMapW));
    if (viewport_.getBounds() != a) viewport_.setBounds(a);
}

void PropertiesPane::openFor(const std::string& name) {
    if (!host_.model().byName(name)) return;
    auto it = windows_.find(name);
    if (it != windows_.end()) {
        it->second->syncToModel();
        it->second->toFront(true);
        setSelected(name);
        layoutBlocks();
        return;
    }

    auto w = std::make_unique<ParameterWindow>(host_, name);
    w->onClose = [this](const std::string& nm) { closeFor(nm); };
    w->onDetach = [this](const std::string& nm) { detach(nm); };
    w->onMove = [this](const std::string& nm, int d) { moveInOrder(nm, d); };
    w->onOpenPluginUI = [this](const std::string& nm) { if (onOpenPluginUI) onOpenPluginUI(nm); };
    w->onMoved = [this](const std::string& nm, juce::Point<int>) { droppedAt(nm); };
    w->onSelect = [this](const std::string& nm) {
        select(nm, false);
        if (onSelect) onSelect(nm);
    };
    w->onAutomationChanged = [this] { if (onAutomationChanged) onAutomationChanged(); };
    w->onContentResized = [this, name] {
        if (auto fit = floating_.find(name); fit != floating_.end()) fit->second->fitContent();
        layoutBlocks();
    };
    w->onResizeGesture = [this](const std::string& nm, int pw, int ph, bool done) {
        handleResizeGesture(nm, pw, ph, done);
    };
    w->onDragPreview = [this](const std::string& nm) { showDropPreview(nm); };
    w->onDragStep = [this](const std::string& nm, juce::Point<int> at) { followDrag(nm, at); };
    w->onDragBegin = [this](const std::string& nm) { beginGroupDrag(nm); };
    w->onDragTo = [this](const std::string& nm, juce::Point<int> want) { return dragGroupTo(nm, want); };
    w->onAddToSelection = [this](const std::string& nm) { toggleInGroup(nm); };
    w->onClicked = [this](const std::string& nm) {
        group_ = {nm};
        showGroup();
    };
    const auto stored = host_.editorPosition(name);
    host_.setEditorState(name, stored.x >= 0 ? stored : w->getPosition(), true);
    surface_.addAndMakeVisible(*w);
    windows_[name] = std::move(w);
    layoutBlocks();
    setSelected(name);
    if (host_.editorFloating(name)) detach(name);
}

void PropertiesPane::closeFor(const std::string& name) {
    detachedAlone_.erase(name);
    auto it = windows_.find(name);
    if (it == windows_.end()) return;
    if (auto fit = floating_.find(name); fit != floating_.end()) {
        fit->second->releaseContent();
        floating_.erase(fit);
    }
    const auto keep = mode_ == LayoutMode::Blocks ? it->second->getPosition()
                                                  : host_.editorPosition(name);
    host_.setEditorState(name, keep, false);
    windows_.erase(it);
    placedFree_.erase(name);
    group_.erase(name);
    groupFrom_.erase(name);
    if (selected_ == name) selected_.clear();
    if (mode_ == LayoutMode::Rack) layoutBlocks();
    else updateSurfaceSize();
}

std::vector<std::string> PropertiesPane::unopenedInStoredOrder() const {
    std::vector<std::string> names;
    for (auto& c : host_.model().organisms)
        if (host_.editorVisible(c.name) && windows_.find(c.name) == windows_.end())
            names.push_back(c.name);
    std::stable_sort(names.begin(), names.end(), [&](const std::string& a, const std::string& b) {
        return host_.editorPosition(a).y < host_.editorPosition(b).y;
    });
    return names;
}

void PropertiesPane::syncFromModel() {
    prune();
    for (const auto& n : unopenedInStoredOrder()) openFor(n);
    layoutBlocks();
}

void PropertiesPane::followRename(const std::string& from, const std::string& to) {
    if (windows_.count(from) == 0) return;
    const auto rekey = [&](std::set<std::string>& names) {
        if (names.erase(from) > 0) names.insert(to);
    };
    rekey(placedFree_);
    rekey(detachedAlone_);
    auto group = group_;
    rekey(group);
    const auto selected = selected_ == from ? to : selected_;
    const auto slot = std::find(order_.begin(), order_.end(), from) - order_.begin();
    syncFromModel();
    if (auto it = std::find(order_.begin(), order_.end(), to); it != order_.end()) {
        order_.erase(it);
        order_.insert(order_.begin() + std::min<std::ptrdiff_t>(slot, (std::ptrdiff_t) order_.size()), to);
        layoutBlocks();
    }
    group_ = std::move(group);
    selected_ = selected;
    showGroup();
}

void PropertiesPane::reload() {
    prune();
    for (const auto& n : unopenedInStoredOrder()) openFor(n);
    for (auto& [n, w] : windows_) w->reloadValues();
    layoutBlocks();
}

void PropertiesPane::reloadValuesFor(const std::string& name) {
    auto it = windows_.find(name);
    if (it != windows_.end()) it->second->reloadValues();
}

void PropertiesPane::refreshPresetState() {
    for (auto& [n, w] : windows_) w->refreshPresetState();
}

void PropertiesPane::refreshLiveValues() {
    for (auto& [n, w] : windows_) w->refreshLiveValues();
}

void PropertiesPane::refreshTextEdits() {
    const unsigned stamp = host_.textStamp();
    if (stamp == textStamp_) return;
    textStamp_ = stamp;
    for (auto& [n, w] : windows_) w->reloadTextValues();
}

void PropertiesPane::clearAll() {
    for (auto& [n, fw] : floating_) fw->releaseContent();
    floating_.clear();
    windows_.clear();
    placedFree_.clear();
    group_.clear();
    groupFrom_.clear();
    selected_.clear();
    updateSurfaceSize();
}

void PropertiesPane::prune() {
    bool removed = false;
    for (auto it = windows_.begin(); it != windows_.end();) {
        if (!host_.model().byName(it->first)) {
            if (selected_ == it->first) selected_.clear();
            placedFree_.erase(it->first);
            group_.erase(it->first);
            groupFrom_.erase(it->first);
            if (auto fit = floating_.find(it->first); fit != floating_.end()) {
                fit->second->releaseContent();
                floating_.erase(fit);
            }
            it = windows_.erase(it);
            removed = true;
        } else {
            ++it;
        }
    }
    if (!removed) return;
    if (mode_ == LayoutMode::Rack) layoutBlocks();
    else updateSurfaceSize();
}

void PropertiesPane::releaseEmbeddedEditors() {
    for (auto& [n, w] : windows_) w->releaseEmbedded();
}

void PropertiesPane::releaseEmbedded(const std::string& name) {
    if (auto it = windows_.find(name); it != windows_.end()) it->second->releaseEmbedded();
}

void PropertiesPane::releaseEmbeddedEditorsWhere(
    const std::function<bool(const std::string&)>& doomed) {
    for (auto& [n, w] : windows_)
        if (doomed(n)) w->releaseEmbedded();
}

std::optional<juce::Rectangle<int>> PropertiesPane::controlScreenBounds(const std::string& organism,
                                                                       const std::string& param) const {
    const auto it = windows_.find(organism);
    if (it == windows_.end()) return std::nullopt;
    auto* editor = dynamic_cast<LayoutEditor*>(it->second->editor());
    if (editor == nullptr || !editor->isShowing()) return std::nullopt;
    const auto r = editor->face().placedBounds(param);
    if (!r || r->w <= 0 || r->h <= 0) return std::nullopt;
    return editor->localAreaToGlobal(juce::Rectangle<int>(r->x, r->y, r->w, r->h));
}

std::optional<juce::Rectangle<int>> PropertiesPane::reclassScreenBounds(const std::string& organism) const {
    return controlScreenBounds(organism, Faceplate::kReclassSlot);
}

}

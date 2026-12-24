// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/editor/Caution.h"
#include "gui/properties/BarButton.h"
#include "gui/editor/OrganismEditor.h"
#include "gui/app/Dock.h"
#include "gui/host/PropertiesHost.h"
#include "gui/properties/PresetRail.h"
#include "gui/properties/SizeGrip.h"
#include "gui/app/ViewSwitch.h"
#include "gui/common/Localisation.h"
#include "gui/properties/PaneMap.h"
#include "gui/properties/ParameterWindow.h"
#include "gui/app/FloatingWindows.h"
#include "gui/common/ScrollDirection.h"

namespace hum {

class EmbeddedPluginView;
class DeviceStripView;

class PropertiesPane : public juce::Component {
public:
    enum class LayoutMode { Rack, Blocks };

    explicit PropertiesPane(PropertiesHost& host) : host_(host) {
        addAndMakeVisible(viewport_);
        viewport_.setViewedComponent(&surface_, false);
        viewport_.setScrollBarsShown(false, false);
        viewport_.onScrolled = [this] {
            map_.repaint();
            mapAcross_.repaint();
            flushVisibleLayouts();
            followScroll();
        };
        viewport_.onContentResized = [this] { placeView(); };
        addAndMakeVisible(map_);
        addChildComponent(mapAcross_);
        surface_.addChildComponent(ghost_);
        surface_.addChildComponent(band_);
        buildModeStrip();
    }

    void setLayoutMode(LayoutMode m);
    LayoutMode layoutMode() const { return mode_; }
    static constexpr int kMostColumns = 4;
    void setRackColumns(int columns);
    int rackColumns() const { return rackColumns_; }
    static int columnsFor(int chosen, int width);
    juce::ComboBox& columnsBoxForTest() { return columnsBox_; }
    void setSnap(bool on);
    bool snaps() const { return snap_; }
    juce::String layoutTipForTest(bool free) const {
        return modeSwitch_.tipAt({free ? modeSwitch_.getWidth() - 1 : 0, modeSwitch_.getHeight() / 2});
    }
    juce::Button& snapButtonForTest() { return snapBtn_; }
    juce::Viewport& viewportForTest() { return viewport_; }
    juce::Component& surfaceForTest() { return surface_; }
    const std::set<std::string>& groupForTest() const { return group_; }

    void openFor(const std::string& name);
    void closeFor(const std::string& name);
    std::optional<juce::Rectangle<int>> controlScreenBounds(const std::string& organism,
                                                            const std::string& param) const;
    std::optional<juce::Rectangle<int>> reclassScreenBounds(const std::string& organism) const;
    void expandFor(const std::string& name) {
        auto it = windows_.find(name);
        if (it != windows_.end()) it->second->setCollapsed(false);
    }
    void syncFromModel();
    void followRename(const std::string& from, const std::string& to);
    void setDragLayout(bool on);
    void moveInOrder(const std::string& name, int delta);
    void autoArrangeFree();
    void closeFloatingForTest(const std::string& name);
    juce::Rectangle<int> floatingBoundsForTest(const std::string& name) const {
        auto it = floating_.find(name);
        return it == floating_.end() ? juce::Rectangle<int>() : it->second->getBounds();
    }
    juce::Rectangle<float> mapLensForTest() const { return map_.lens(); }
    juce::Rectangle<int> mapBoundsForTest() const { return map_.getBounds(); }
    void mapPressForTest(juce::Point<int> p) { map_.pressAt(p); }
    void mapDragForTest(juce::Point<int> p) { map_.dragAt(p); }
    void mapReleaseForTest(juce::Point<int> p, bool dragged) {
        const auto now = juce::Time::getCurrentTime();
        const juce::MouseEvent e(juce::Desktop::getInstance().getMainMouseSource(),
                                 p.toFloat(), juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                 &map_, &map_, now, p.toFloat(), now, 1, dragged);
        map_.mouseUp(e);
    }
    int viewYForTest() const { return viewport_.getViewPositionY(); }
    bool horizontalScrollShowingForTest() const { return mapAcross_.isVisible(); }
    BoxMap& mapAcrossForTest() { return mapAcross_; }
    juce::Point<int> surfaceWidthForTest() const {
        return {surface_.getWidth(), viewport_.getMaximumVisibleWidth()};
    }
    juce::Point<int> floatingMinimumForTest(const std::string& name) const {
        auto it = floating_.find(name);
        if (it == floating_.end()) return {};
        const auto* c = it->second->getConstrainer();
        return c == nullptr ? juce::Point<int>()
                            : juce::Point<int>(c->getMinimumWidth(), c->getMinimumHeight());
    }
    juce::Point<int> floatingWmMinimumForTest(const std::string& name) const {
        auto it = floating_.find(name);
        return it == floating_.end() ? juce::Point<int>()
                                     : windowManagerMinimum(*it->second);
    }
    void sizeFloatingForTest(const std::string& name, int w, int h) {
        auto it = floating_.find(name);
        if (it != floating_.end())
            it->second->setBoundsConstrained(it->second->getBounds().withSize(w, h));
    }
    void detach(const std::string& name);
    void openDetached(const std::string& name);
    void redock(const std::string& name);
    bool isFloating(const std::string& name) const { return floating_.count(name) > 0; }
    std::function<bool(const juce::KeyPress&)> onFloatKey;
    std::function<bool(bool)> onFloatKeyState;
    void reload();
    void refreshLiveValues();
    void refreshTextEdits();
    void refreshPresetState();
    void reloadValuesFor(const std::string& name);
    void clearAll();
    void prune();

    void setSelected(const std::string& name);
    const std::string& selectedForTest() const { return selected_; }
    int revealYFor(const std::string& name);

    void releaseEmbeddedEditors();
    void releaseEmbedded(const std::string& name);
    void releaseEmbeddedEditorsWhere(const std::function<bool(const std::string&)>& doomed);

    OrganismEditor* editorFor(const std::string& name) const {
        auto it = windows_.find(name);
        return it != windows_.end() ? it->second->editor() : nullptr;
    }
    ParameterWindow* boxFor(const std::string& name) const {
        auto it = windows_.find(name);
        return it != windows_.end() ? it->second.get() : nullptr;
    }
    juce::Component* embeddedViewFor(const std::string& name) const {
        auto it = windows_.find(name);
        return it != windows_.end() ? it->second->embeddedView() : nullptr;
    }

    std::function<void(const std::string&)> onSelect;
    std::function<void(const std::string&)> onOpenPluginUI;
    std::function<void()> onAutomationChanged;
    std::function<void(const std::string&)> onAddOrganism;

    void resized() override;
    void paint(juce::Graphics&) override;

private:
    static constexpr int kModeH = 22;
    static constexpr int kMapW  = 32;
    class Surface : public juce::Component {
    public:
        explicit Surface(PropertiesPane& o) : owner_(o) {}
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void mouseDrag(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent&) override;
    private:
        PropertiesPane& owner_;
    };

    class GhostOverlay : public juce::Component {
    public:
        GhostOverlay() { setInterceptsMouseClicks(false, false); }
        void paint(juce::Graphics& g) override;
    };

    class BandOverlay : public juce::Component {
    public:
        BandOverlay() { setInterceptsMouseClicks(false, false); }
        void paint(juce::Graphics& g) override;
    };

    void updateSurfaceSize();
    void placeView();
    void visitBoxes(const BoxMap::Visit& visit) const;
    void layoutBlocks();
    void flushVisibleLayouts();
    std::vector<std::string> unopenedInStoredOrder() const;
    bool dragLayout_ = false;
    std::map<std::string, std::unique_ptr<FloatingBoxWindow>> floating_;
    std::set<std::string> detachedAlone_;
    void ensureOrder();
    void reflowFromDrop();
    void buildModeStrip();
    std::map<std::string, juce::Rectangle<int>> computeLayout(
        const std::vector<std::string>& ord) const;
    std::vector<std::string> orderByPosition() const;
    void handleResizeGesture(const std::string&, int w, int h, bool done);
    void showDropPreview(const std::string& name);
    void droppedAt(const std::string& name);
    void showGhost(juce::Rectangle<int> r);
    void hideGhost();
    void select(const std::string& name, bool reveal);
    void followDrag(const std::string& name, juce::Point<int> screenPos);
    juce::Point<int> snapFree(juce::Point<int> p) const;
    void placeFree(const std::string& name, juce::Point<int> p);
    int columnsBoxWidth();
    static constexpr int kComboArrowRoom = 30;
    juce::Point<int> nearestFreePos(juce::Point<int> want, juce::Point<int> size,
                                    const std::string& exclude) const;
    void resolveFreeOverlaps(const std::string& fixedName);
    juce::Point<int> freeOffset(std::vector<juce::Rectangle<int>> rects,
                                const std::set<std::string>& movers) const;
    void showGroup();
    void toggleInGroup(const std::string& name);
    void beginBand(juce::Point<int> screen, bool adding);
    void dragBand(juce::Point<int> screen);
    void endBand(bool dragged);
    void beginGroupDrag(const std::string& name);
    juce::Point<int> dragGroupTo(const std::string& name, juce::Point<int> want);
    void dropGroup(const std::string& name);
    juce::Rectangle<int> movingBounds(const std::string& name) const;
    void followScroll();
    static constexpr int kDragEdge = 36, kDragSpeed = 24, kDragRoom = 96, kBandRepeatMs = 30;

    PropertiesHost& host_;
    LayoutMode mode_ = LayoutMode::Rack;
    ViewSwitch modeSwitch_{ false};
    juce::TextButton arrangeBtn_{tr("properties-pane.arrange", "Arrange")};
    juce::TextButton snapBtn_{tr("properties-pane.snap", "Snap")};
    juce::ComboBox columnsBox_;
    bool snap_ = true;
    int rackColumns_ = 0;
    PaneViewport viewport_;
    Surface surface_{*this};
    BoxMap map_{viewport_, BoxMap::Axis::Down, [this](const BoxMap::Visit& v) { visitBoxes(v); }};
    BoxMap mapAcross_{viewport_, BoxMap::Axis::Across, [this](const BoxMap::Visit& v) { visitBoxes(v); }};
    juce::Rectangle<int> viewArea_;
    GhostOverlay ghost_;
    BandOverlay band_;
    std::set<std::string> group_, bandBase_;
    std::map<std::string, juce::Point<int>> groupFrom_;
    std::string draggedBox_;
    juce::Point<int> bandFrom_;
    bool banding_ = false;
    std::map<std::string, std::unique_ptr<ParameterWindow>> windows_;
    std::vector<std::string> order_;
    std::set<std::string> placedFree_;
    std::string selected_;
    unsigned textStamp_ = (unsigned) -1;

    friend class Surface;
};

}

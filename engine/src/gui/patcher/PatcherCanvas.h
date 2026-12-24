// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <map>
#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/graph/PodModel.h"
#include "gui/host/PatcherHost.h"
#include "gui/host/PodClip.h"
#include "gui/patcher/PatchView.h"
#include "gui/patcher/PatcherHostSource.h"

namespace hum {

struct PatcherSourceHolder {
    explicit PatcherSourceHolder(PatcherHost& host) : patchSource(host) {}
    PatcherHostSource patchSource;
};

class PatcherCanvas : private PatcherSourceHolder,
                      public PatchView,
                      public juce::TooltipClient,
                      public juce::FileDragAndDropTarget,
                      public juce::DragAndDropTarget {
public:
    explicit PatcherCanvas(PatcherHost& host)
        : PatcherSourceHolder(host), PatchView(patchSource), host_(host) {
        setWantsKeyboardFocus(true);
    }
    ~PatcherCanvas() override;

    std::function<void(const std::string&)> onSelect;
    std::function<void(const std::string&)> onActivate;
    std::function<void(const std::string&)> onDetach;
    std::function<void(const std::string&)> onOpenPluginUI;
    std::function<void(const std::string&)> onRandomisePod;
    std::function<void(const std::string&, juce::Point<int>)> onMapPodRandom;
    std::function<void(const std::string&)> onOpenVisuals;
    std::function<void(const std::string&)> onRecordNode;
    std::function<void(const std::string&, juce::Point<int>)> onAddRequest;
    std::function<void(const std::string&, juce::Point<int>)> onDropRequest;
    std::function<void()> onUndoRedo;

    void enterScopeForTest(const std::string& scope) { scope_ = scope; refresh(); }
    int dragHintsForTest(const std::string& node, bool control) {
        selection_ = {node};
        primary_ = node;
        updateDragHints();
        int n = 0;
        for (const auto& e : proxConnections_) n += e.control == control ? 1 : 0;
        return n;
    }
    void commitDragHintsForTest() { commitDragHints(); }
    void removeBendsOfChosenForTest() { removeBends(liveSelectedCords()); }
    void styleChosenForTest(CordStyle style) { setCordStyle(liveSelectedCords(), style); }
    struct CordLooks {
        bool any = false;
        bool bent = false;
        std::optional<CordStyle> style;
        void add(const CordShape& shape);
    };
    CordLooks allCords();
    void setAllCords(CordStyle style);
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override { fileDragMove(files, x, y); }
    void fileDragMove(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;
    bool isInterestedInDragSource(const SourceDetails& details) override;
    void itemDropped(const SourceDetails& details) override;
    const std::string& dropIntoForTest() const { return dropInto_; }
    const std::set<std::string>& noteSelectionForTest() const { return noteSelection_; }
    std::string gripAtForTest(juce::Point<int> p) { return gripAt(p); }
    void quietRefusalsForTest() { quietRefusals_ = true; }
    void pictureFileForTest(const juce::File& file) { pictureFileForTest_ = file; }
    const juce::String& lastPictureRefusalForTest() const { return lastPictureRefusal_; }
    std::string addPictureFrom(const juce::File& file, juce::Point<int> at, bool fillWindow = false);
    bool replacePictureFrom(const std::string& id, const juce::File& file);
    std::vector<std::string> annotationsUnderForTest(juce::Point<int> p) { return annotationsUnder(p); }
    int annotationItemForTest(const std::vector<std::string>& under, const std::string& id, const juce::String& text);
    int backdropItemForTest(const juce::String& text);
    static constexpr int kMostVideoSources = 300;
    std::vector<std::string> videoSourcesForTest() { return videoSources(); }
    std::string backdropForTest() const { return backdropInScope(); }
    juce::TextEditor* noteFieldForTest() { return noteField_.get(); }
    juce::Component* noteGripForTest() { return noteGrip_.get(); }
    void startNewNote(juce::Point<int> at);
    void openNoteEditor(const std::string& id);
    void closeNoteEditor(bool keep);
    bool keyWhileEditingNote(const juce::KeyPress& k);
    juce::PopupMenu addMenuForTest();
    juce::PopupMenu addMenuForTest(juce::Point<int> at);
    int addMenusShownForTest() const { return addMenusShown_; }
    juce::Point<int> lastAddMenuAtForTest() const { return lastAddMenuAt_; }
    void pickFromAddMenuForTest(int itemId, juce::Point<int> at);
    juce::PopupMenu nodeMenuForTest(const std::string& node);
    void pickFromNodeMenuForTest(const std::string& node, int itemId);
    void dropNewOrganisms(const std::string& className, const std::vector<std::string>& paths, juce::Point<int> at);

    juce::Point<int> screenPointOf(juce::Point<int> modelPoint) const { return localPointToGlobal(viewPos(modelPoint)); }
    juce::Point<int> newPodAnchorForTest(juce::Point<int> at) const { return newPodAnchor(at); }
    std::string newPodForTest(int ins, int outs, juce::Point<int> at) { return createPodHere(ins, outs, 0, 0, true, at); }
    void openAddMenuAt(juce::Point<int> modelPoint);
    void openPickerAt(juce::Point<int> modelPoint);
    std::optional<juce::Point<int>> portScreenPoint(const std::string& node, int port, bool outlet, bool midi, bool video);
    void showGhostCord(const std::string& node, int outlet, bool midi, bool video, juce::Point<int> screenEnd);
    void hideGhostCord();

    void refresh();
    void select(const std::string& n);
    void enterPod(const std::string& pod);
    void exitToScope(const std::string& scope);

    void autoArrange(bool onlySelection = true);
    void autoArrangeScope(const std::string& scope);
    bool arrangesSelection() const;
    void renameSelection();
    void copySelection();
    void cutSelection();
    void pasteClipboard();
    void duplicateSelection();
    void deleteSelection();
    void selectAll();
    void undo();
    void redo();

    juce::String getTooltip() override;

    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    void modifierKeysChanged(const juce::ModifierKeys&) override;
    bool keyPressed(const juce::KeyPress&) override;

    void parentHierarchyChanged() override;

private:

    struct ShownCord {
        Edge real;
        std::string srcNode;
        int srcPort = 0;
        std::string dstNode;
        int dstPort = 0;
        int channel = 0;
    };
    struct Carried { ShownCord cord; int shift = 0; };

    std::vector<ShownCord> shownCords(bool midi, bool video, bool control) const;
    std::vector<ShownCord> cordsAt(const PortRef& at) const;
    bool grabbable(const PortRef& at, const juce::ModifierKeys& mods) const;
    bool beginGrab(const PortRef& at, juce::Point<int> p, const juce::ModifierKeys& mods);
    void dragGrab(juce::Point<int> p);
    void dropGrab(juce::Point<int> p, const juce::ModifierKeys& mods);
    void cancelGrab();
    bool landingAt(juce::Point<int> p, PortRef& out);
    bool fitsDrag(const PortRef& t) const override;
    bool isDragAnchor(const PortRef& t) const override;
    bool cordInHand() const override { return drag_ == Drag::Cord || (drag_ == Drag::Grab && grabLifted_); }
    void noteRefusal(juce::Point<int> p);
    bool pairFits(const PortRef& at) const;
    std::vector<std::pair<int, int>> cordsForDrop(const std::string& node, int port,
                                                  const juce::ModifierKeys& mods) const;
    void dropAudioCords(const std::string& node, int port, const juce::ModifierKeys& mods);
    void moveCarried(const PortRef& to, const juce::ModifierKeys& mods);
    void reconnect(const ShownCord& c, const PortRef& to, int port);
    void removeCord(const Edge& e);
    bool isCarried(const Edge& e) const override;
    std::vector<CordLine> carriedLines() override;
    void toggleCord(const Edge& e);
    void forgetCords(const std::vector<Edge>& cords);
    std::vector<Edge> liveSelectedCords();
    static CordId idOf(const Edge& e);
    bool pressBend(const juce::MouseEvent& e, juce::Point<int> p);
    bool pressCord(juce::Point<int> p, bool additive);
    void selectOnlyCord(const Edge& cord);
    void beginBend(const CordLine& line, const cords::Pull& pull, juce::Point<int> p);
    void dragBend(juce::Point<int> p, bool withTwin, bool freely);
    bool twinOf(const CordLine& line, const std::vector<CordLine>& lines, CordLine& out) const;
    static float gapTo(const CordLine& line, const CordLine& twin);
    static CordShape besideShape(const CordLine& line, const CordShape& shape, const CordLine& twin);
    void applyShapes(const std::vector<std::pair<Edge, CordShape>>& shapes);
    void dropBend();
    void cancelBend();
    void reshapeCords(const std::vector<Edge>& cords, const std::function<void(CordShape&)>& change);
    void removeBend(const Edge& cord, std::size_t index);
    void removeBends(const std::vector<Edge>& cords);
    void setCordStyle(const std::vector<Edge>& cords, CordStyle style);
    CordLooks looksOf(const std::vector<Edge>& cords);
    void captureCarriedBends();
    void moveCarriedBends(juce::Point<int> d);
    void removeBendsAround(const std::set<std::string>& boxes);
    void removeCords(const std::vector<Edge>& cords);
    void beginBand(juce::Point<int> p, bool cords, bool additive);
    void dragBand(juce::Point<int> p);
    bool pressAnnotation(const juce::MouseEvent& e, juce::Point<int> p);
    bool pressFrontAnnotation(const juce::MouseEvent& e, juce::Point<int> p);
    std::string gripAt(juce::Point<int> p);
    juce::MouseCursor gripCursor(const std::string& id, juce::Point<int> p);
    void hoverAnnotation(juce::Point<int> p, bool overBox);
    void captureNotes(const std::string& lead);
    std::optional<juce::Point<int>> moveLead() const;
    void pushMoveUndoOnce(juce::Point<int> moved);
    void moveNotes(juce::Point<int> d);
    void resizeNote(juce::Point<int> p, bool freeShape);
    void selectNotesInBand();
    std::vector<AnnotationModel> selectedNotes() const;
    void pasteNotes(const std::vector<AnnotationModel>& notes, juce::Point<int> offset);
    void removeSelectedNotes();
    bool dropPictures(const juce::StringArray& files, juce::Point<int> at);
    void openEditorFor(const AnnotationModel& a);
    void noteTyped();
    void placeNoteEditor();
    void resizeEditingNote(juce::Point<int> screenDelta);
    void contentResized() override;
    bool liveChildOpen() const override { return noteField_ != nullptr; }
    juce::PopupMenu annotationMenu(const std::string& id);
    void runAnnotationMenuItem(const std::string& id, int result);
    std::vector<std::string> annotationsUnder(juce::Point<int> p);
    void addThingUnderPointer(juce::PopupMenu& menu, const std::vector<std::string>& under);
    bool runAnnotationSubmenuItem(const std::vector<std::string>& under, int result);
    std::string backdropInScope() const;
    void addBackdropSubmenu(juce::PopupMenu& menu, const std::string& id);
    bool runBackdropItem(const std::string& id, int result);
    std::vector<std::string> videoSources();
    juce::PopupMenu sourceMenu(const std::string& current, int base);
    void addBackgroundSubmenu(juce::PopupMenu& menu);
    bool runBackgroundItem(int result, juce::Point<int> at);
    bool showVideoFrom(int index);
    std::vector<std::string> menuSources_;
    void choosePicture(juce::Point<int> at, bool fillWindow);
    void replacePictureDialog(const std::string& id);

    std::vector<DisplayNode> arrangeTargets() const;
    bool arrangeNodes(const std::vector<DisplayNode>& disp);
    void showNewPodDialog(juce::Point<int> at);
    std::string createPodHere(int ins, int outs, int midiIns, int midiOuts, bool stereo, juce::Point<int> at);
    void centrePodInside(const std::string& pod);
    void showScopeView(juce::Viewport& vp);
    std::map<std::string, juce::Point<int>> scopeViews_;
    juce::Point<int> newPodAnchor(juce::Point<int> at) const { return screenPointOf(at); }
    void podFromPatchDialog(juce::Point<int> at);
    void openQuickAdd(juce::Point<int> at, juce::Point<int> screenPos);
    void showPodMenu(const std::string& pod, juce::Point<int> screenPos);
    void renamePodDialog(const std::string& pod);

    struct AddMenu;
    AddMenu buildAddMenu(const std::vector<std::string>& under);
    void runAddMenuItem(const AddMenu& built, int result, juce::Point<int> at, juce::Point<int> screenPos);
    void showAddMenu(juce::Point<int> at, juce::Point<int> screenPos);
    struct NodeMenu;
    NodeMenu buildNodeMenu(const std::string& node);
    void runNodeMenuItem(const NodeMenu& built, int r, juce::Point<int> screenPos);
    void showNodeMenu(const std::string& node, juce::Point<int> screenPos);
    void showCordMenu(const Edge& cord, juce::Point<int> at, juce::Point<int> screenPos,
                      std::optional<std::size_t> dot = {});
    void renameNode(const std::string& node);
    void focusNewNode(const std::string& name);

    void instantiateClones(const std::vector<OrganismModel>& items,
                           const std::map<std::string, juce::Point<int>>& positions,
                           const std::vector<ConnectionModel>& cords,
                           const std::vector<ConnectionModel>& midiCords,
                           const std::vector<ConnectionModel>& videoCords,
                           juce::Point<int> offset);
    void notifySelection();

    void updateDragHints();
    void commitDragHints();

    PatcherHost& host_;
    std::unique_ptr<juce::FileChooser> chooser_;
    juce::File pictureFileForTest_;

    bool beginPan(const juce::MouseEvent& e);
    juce::Point<int> panMouseAnchor_, panViewAnchor_;
    std::string dragLead_;
    juce::Point<int> dragStart_;
    std::map<std::string, juce::Point<int>> origPos_;
    std::set<std::string> bandNodes_;
    std::set<std::string> bandNotes_;
    std::map<std::string, juce::Rectangle<int>> noteOrig_;
    std::string noteLead_;
    juce::Rectangle<int> resizeFrom_;
    AnnotationPainter::Corner resizeCorner_ = AnnotationPainter::Corner::BottomRight;
    bool moveUndoPushed_ = false;
    bool quietRefusals_ = false;
    juce::String lastPictureRefusal_;
    std::vector<AnnotationModel> clipboardNotes_;
    std::unique_ptr<juce::TextEditor> noteField_;
    std::unique_ptr<juce::Component> noteGrip_;
    int addMenusShown_ = 0;
    juce::Point<int> lastAddMenuAt_;
    juce::Rectangle<int> noteGripFrom_;
    AnnotationModel editing_;
    bool editingWasNew_ = false;
    bool noteEdited_ = false;
    int noteEditorGen_ = 0;
    std::vector<Edge> bandCords_;
    std::optional<CordLine> bendTwin_;
    std::vector<CordBend> bendOthers_;
    cords::Pull bendPull_;
    std::vector<std::pair<CordId, CordShape>> origBends_;

    std::vector<OrganismModel> clipboard_;
    std::map<std::string, juce::Point<int>> clipboardPos_;
    std::vector<ConnectionModel> clipboardCords_;
    std::vector<ConnectionModel> clipboardMidiCords_;
    std::vector<ConnectionModel> clipboardVideoCords_;
    std::vector<PodClip> podClipboard_;
    int pasteCount_ = 0;

    static constexpr int kCrumbH = 24;
public:
    int topBarHeight() const { return scope_.empty() ? 0 : kCrumbH; }
    juce::Rectangle<int> crumbBarForTest() const { return crumbBar_.isVisible() ? crumbBar_.getBounds() : juce::Rectangle<int>{}; }
private:

    class CrumbBar : public juce::Component {
    public:
        explicit CrumbBar(PatcherCanvas& c) : canvas_(c) {}
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void parentSizeChanged() override { layoutInViewport(); }
        void layoutInViewport();
    private:
        PatcherCanvas& canvas_;
        std::vector<std::pair<juce::Rectangle<int>, std::string>> crumbs_;
    };
    CrumbBar crumbBar_{*this};
    void coveredLeftChanged() override { crumbBar_.layoutInViewport(); }
    void updateCrumbBar();

    std::vector<Carried> carried_;
    PortRef grabFrom_;
    juce::Point<int> grabStart_;
    bool grabLifted_ = false;

};

}

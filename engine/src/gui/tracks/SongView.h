// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "hum/Pattern.h"
#include "core/timeline/RowOrder.h"
#include "gui/tracks/ClipDetail.h"
#include "gui/host/EngineHostAutomation.h"
#include "gui/host/EngineHostClips.h"
#include "gui/host/EngineHostMidiControl.h"
#include "gui/host/EngineHostPattern.h"
#include "gui/host/TracksHost.h"
#include "gui/tracks/TimelineContext.h"
#include "gui/tracks/TimelineView.h"
#include "gui/tracks/TracksGeometry.h"
#include "gui/pianoroll/NoteEdit.h"
#include "gui/tracks/TimelineChips.h"
#include "gui/tracks/TrackMeter.h"
#include "gui/tracks/BlockLaneGesture.h"
#include "gui/tracks/TimelineItems.h"
#include "gui/tracks/TracksLayout.h"
#include "gui/tracks/ZoomBar.h"

namespace hum {

class SongView : public juce::Component, public juce::TooltipClient {
public:
    class Context : public TimelineContext {
    public:
        virtual std::string pinnedRow() const = 0;
        virtual void enterTrack(const std::string& node) = 0;
        virtual void enterClip(const std::string& node, int clipId) = 0;
        virtual void liveTargetsChanged() = 0;
        virtual void nodeSelected(const std::string& node) = 0;
        virtual void patchChanged() = 0;
        virtual void openClip(const std::string& node, int clip) = 0;
        virtual void openAutomation(const std::string& node, const std::string& param) = 0;
        virtual void openBoxDetail(const std::string& node) = 0;
    };

    SongView(Context& ctx, TimelineView& view) : ctx_(ctx), view_(view) { setOpaque(true); }

    void rebuild();
    void rebuildSlots();
    void applyVScroll(int v);
    int rowHeight() const { return rowH_; }
    void setRowHeight(int h);
    static constexpr int kRowHMin = 22, kRowHMax = 180;
    static constexpr int kInputChipBottom = 36, kDestChipBottom = 55;

    bool inBox() const { return !boxNode_.empty(); }
    const std::string& boxNode() const { return boxNode_; }
    void enterBox(const std::string& node);
    void leaveBox();
    bool dragging() const { return drag_ != Drag::None; }
    void clearSelections();
    std::vector<std::string> noteRows() const;
    void repaintCutGuide();
    void repaintRecordingRows();

    bool keyPressed(const juce::KeyPress&) override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    juce::String getTooltip() override;

    bool isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails&);
    void itemDropped(const juce::DragAndDropTarget::SourceDetails&);
    static bool isInterestedInFileDrag(const juce::StringArray& files);
    void filesDropped(const juce::StringArray& files, int x, int y);
    void setDropHot(bool hot);

    int rowCount() const { return (int) rows_.size(); }
    void muteClick(const std::string& node, bool muted, bool everyTrack);
    void soloClick(const std::string& node, bool soloed, bool everyTrack, bool only);
    std::string rowNameForTest(int row) const {
        return row >= 0 && row < (int) rows_.size() ? rows_[(size_t) row] : std::string();
    }
    std::string selectedNoteNode() const;
    void expandRow(const std::string& node);
    void expandAll();
    std::string addTrack(bool audio, const std::string& target);
    std::string addMidiTrack();
    void showAddTrackMenu(juce::Point<int> screenPos);
    enum class NewTrack { Audio = 1, Midi = 3, Video = 4 };
    std::string makeTrack(NewTrack kind);
    void placeTracedMelody(const ClipEditor::ClipInfo& ci, const std::vector<NoteEvent>& notes);
    int placeMidiFile(const std::string& node, int atTick, const juce::File& f);
    std::string dropTargetMidiNode(int y);
    void convertClipToMidi(const std::string& node, const ClipEditor::ClipInfo& ci);
    void stretchClip(const std::string& node, int clip, const ClipEditor::ClipInfo& ci, double factor);
    juce::Rectangle<int> clipBounds(int row, const ClipEditor::ClipInfo& ci) const;
    static bool showsFramestrip(const ClipEditor::ClipInfo& ci) { return ci.isVideo || ci.isCompound; }
    void deleteRow(const std::string& node);
    int cutAtPlayhead();
    int clipsUnderPlayhead() const;
    bool ownsRow(const std::string& node) const;
    bool recordable(const std::string& node) const;
    void selectTrack(int row, bool range, bool toggle);
    std::vector<std::string> selectedTracks() const;
    void deleteRows(const std::vector<std::string>& nodes);
    bool deleteSelectedTracks();
    void commitLine(const std::string& node, const std::string& param,
                    double b0, double v0, double b1, double v1);
    void pencilStep(const std::string& node, const std::string& param, double beat, double v);
    int clipIndexOfId(const std::string& node, int id) const;
    enum class GhostChoice { RemoveLoop = 1, CopyHere };
    static juce::PopupMenu ghostMenu();
    void applyGhostChoice(GhostChoice choice, const std::string& node, int clipId, int repeatStart);
    int ghostAtForTest(int row, juce::Point<int> p, int& repeatStart) const { return ghostAt(row, p, repeatStart); }
    void setClipboard(PatternChannel data, int spanTicks);
    bool pasteClipboardInto(const std::string& node, int atTick);

    const std::vector<trackslayout::Slot>& slotsForTest() const { return slots_; }
    int slotCountForTest() const { return (int) slots_.size(); }
    std::vector<double> selectedBlockStartsForTest() const {
        std::vector<double> out;
        for (const auto& r : sel_)
            if (r.kind == timeline::ItemRef::Kind::Block) out.push_back(blockStartOf(r));
        std::sort(out.begin(), out.end());
        return out;
    }
    int foldedLaneCountForTest(int row) const;
    int rowOfForTest(const std::string& node) const;
    void placeRowBelow(const std::string& node, const std::string& anchor);
    bool rowDragLiveForTest() const { return rowDrag_.live; }
    void foldRowForTest(const std::string& node) { expanded_.erase(node); rebuildSlots(); }
    juce::Rectangle<int> inputBoxForTest(int row) const { return inputBox(row); }
    int slotHeightForTest(int i) const { return slots_[(size_t) i].h; }
    int slotKindForTest(int i) const { return (int) slots_[(size_t) i].kind; }
    int selectedClipCountForTest() const { return (int) selectedClipList().size(); }
    void selectClipForTest(int row, int clip) { selectClip(row, clip); }
    void selectTrackForTest(int row, bool range, bool toggle) { selectTrack(row, range, toggle); }
    int selectedRowForTest() const { return selClipRow_; }
    int mergeSelectionForTest() { return mergeSelection(); }
    juce::String mergeRefusalForTest() const { return mergeRefusal(); }
    bool nodeHasMuteParamForTest(const std::string& n) const { return nodeHasMuteParam(n); }
    bool nodeMutedForTest(const std::string& n) const { return nodeMuted(n); }
    void setNodeMutedForTest(const std::string& n, bool m) { setNodeMuted(n, m); }
    juce::Rectangle<int> muteBoxForTest(int row) const { return muteBox(row); }
    juce::Rectangle<int> soloBoxForTest(int row) const { return soloBox(row); }
    juce::Rectangle<int> recBoxForTest(int row) const { return recBox(row); }
    juce::Rectangle<int> autoSwitchBoxForTest(int row) const { return autoSwitchBox(row); }
    const char* mapTargetForTest(int row, juce::Point<int> p) const { return headerMapTarget(row, p); }
    juce::Rectangle<int> meterBoxForTest(int row) const { return meterBox(row); }
    trackmeter::Source meterSourceForTest(int row) const { return meterSourceOf(row); }
    void feedMeterForTest(int row, float peak) { meters_[rows_[(size_t) row]].take(peak, 0.0); }
    float meterFillForTest(int row) const {
        const auto it = meters_.find(rows_[(size_t) row]);
        return it != meters_.end() ? it->second.fill() : 0.0f;
    }
    juce::Rectangle<int> chipBoundsForTest(int row, const ClipEditor::ClipInfo& ci) const {
        return clipChipBounds(row, ci);
    }
    void selectPointsForTest(int slot, std::set<int> idx) { selPtSlot_ = slot; selPts_ = std::move(idx); }
    void sweepPointsForTest(juce::Point<int> from, juce::Point<int> to);
    int selectedPointCountForTest() const;
    bool rangeActiveForTest() const { return ptRange_.active; }
    double rangeFromForTest() const { return ptRange_.from; }
    double rangeToForTest() const { return ptRange_.to; }
    juce::Point<int> pointPosForTest(int slot, int index) const;
    void clearSelectionsForTest() { clearSelections(); }
    bool deleteSelectedPointsForTest() { return deleteSelectedPoints(); }
    int selectedLaneCountForTest() const { return (int) selectedLanes().size(); }
    int selectedClipsForTest() const { return selectedClipsN(); }
    juce::Rectangle<int> boxBoundsForTest(int row, int box) const {
        return boxBounds(row, host().automation().boxes()[(size_t) box]);
    }
    int selectedBoxesForTest() const { return selectedBoxesN(); }
    enum class PointOp { Quantise, Thin, Smooth, Linear, Log, Exp, Duplicate };
    bool pointOpForTest(PointOp op) { return applyPointOp(op); }
    bool pastePointsAtForTest(int slot, double beat) { return pastePointsAt(slot, beat); }
    bool copyPastePointsForTest(double atBeat) { copySelectedPoints(); return pastePoints(atBeat); }

private:
    using Tool = noteedit::Tool;
    static constexpr int kTopH = tracksgeo::kTopH;
    static constexpr int kStripW = tracksgeo::kStripW, kLaneH = 32;
    static constexpr int kClipEdgeGrab = tracksgeo::kClipEdgeGrab;
    static constexpr int kDuplicateSlopPx = 4;
    static constexpr int kFadeGrip = tracksgeo::kFadeGrip;
    static constexpr int kRowHDefault = 68, kBoxRowH = 26, kPodH = 26;
    static constexpr int kDragOutSlack = 24;
    static constexpr int kMaxReelPaintDepth = 4;
    static constexpr float kChipScale = 2.0f;

    TracksHost& host() const { return ctx_.timelineHost(); }
    juce::Point<int> paneToScreen(juce::Point<int> p) const { return localPointToGlobal(p - getPosition()); }
    juce::MouseEvent paneEvent(const juce::MouseEvent& e) const { return e.getEventRelativeTo(getParentComponent()); }
    void repaintPane(juce::Rectangle<int> r) { repaint(r - getPosition()); }
    void repaintAll() { ctx_.viewChanged(); }
    void repaintRow(int row);
    void showInputMenu(const std::string& node, juce::Point<int> screen);
public:
    void pollInputLights();
    void pollMeters();
private:
    trackmeter::Source meterSourceOf(int row) const;
    void paintRowMeter(juce::Graphics& g, int row) const;
    bool recordParamOn(const std::string& node) const;
    void traceRows(const char* what) const;
    void traceSel(const char* what, const juce::MouseEvent&) const;

    static constexpr int headerH() { return tracksgeo::headerH(); }
    static constexpr int rulerTop() { return tracksgeo::rulerTop(); }
    float beatToX(double beat) const { return view_.beatToX(beat, kStripW); }
    double xToBeat(float x) const { return view_.xToBeat(x, kStripW); }
    float tickToX(int tick) const { return view_.tickToX(tick, kStripW); }
    int xToTick(float x) const { return view_.xToTick(x, kStripW); }
    double gridBeats() const { return ctx_.gridBeats(); }
    double snapBeats(double beat, bool bypass) const { return ctx_.snapBeats(beat, bypass); }
    Tool effectiveTool() const { return ctx_.effectiveTool(); }
    int barTicks() const {
        return std::max(1, (int) std::lround(host().automation().meterAt(host().positionBeats()).quarterNotesPerBar()
                                             * Pattern::kTicksPerBeat));
    }
    int rowTop(int row) const;
    int rowAt(int y) const;

    std::vector<trackslayout::AutoLaneInfo> lanesOf(int row) const;
    bool hasLanes(int row) const { return !lanesOf(row).empty(); }
    bool wantsBoxRow(int row) const;
    int boxRowSlot(int row) const;
    std::string podOfRow(int t) const;
    juce::Rectangle<int> boxFoldBox(const trackslayout::Slot& s) const {
        return {2, s.y + (s.h - 14) / 2, 14, 14};
    }
    juce::Rectangle<int> podFoldBox(const trackslayout::Slot& s) const {
        return {2, s.y + (s.h - 12) / 2, 12, 12};
    }
    static constexpr int kMeterW = 6, kMeterRoom = kMeterW + 6;
    juce::Rectangle<int> muteBox(int row) const { return {kStripW - 72 - kMeterRoom, rowTop(row) + 4, 22, 14}; }
    juce::Rectangle<int> soloBox(int row) const { return {kStripW - 48 - kMeterRoom, rowTop(row) + 4, 22, 14}; }
    juce::Rectangle<int> recBox(int row) const { return {kStripW - 22 - kMeterRoom, rowTop(row) + 4, 22, 14}; }
    juce::Rectangle<int> meterBox(int row) const {
        return {kStripW - kMeterW - 3, rowTop(row) + 4, kMeterW, juce::jmax(0, rowH_ - 9)};
    }
    juce::Rectangle<int> foldBox(int row) const { return {2, rowTop(row) + 4, 14, 14}; }
    int chipX(int row) const { return hasLanes(row) && !wantsBoxRow(row) ? 32 : 18; }
    juce::Rectangle<int> inputBox(int row) const {
        if (rowH_ < kInputChipBottom) return {};
        const auto& node = rows_[(size_t) row];
        return timelinechrome::midiInputChipRect({chipX(row), rowTop(row) + 20, kStripW - 30 - chipX(row), 15},
                                                 host().midi().trackInput(node), host().midi().trackChannel(node));
    }
    juce::Rectangle<int> destRect(int row, const std::string& node) const {
        if (rowH_ < kDestChipBottom) return {};
        return timelinechrome::midiDestChipRect({chipX(row), rowTop(row) + 37, kStripW - kMeterRoom - 2 - chipX(row), 17},
                                                host().model(), node);
    }
    juce::Rectangle<int> destBox(int row, const std::string& node) const { return destRect(row, node).expanded(2); }
    juce::Rectangle<int> heldBox(int row) const { return {kStripW - 16 - kMeterRoom, rowTop(row) + 21, 14, 13}; }
    static constexpr int kAutoSwitchBottom = 35;
    juce::Rectangle<int> autoSwitchBox(int row) const {
        if (rowH_ < kAutoSwitchBottom) return {};
        return {2, rowTop(row) + 21, 14, 13};
    }
    bool hasAutoSwitch(int row) const;
    const char* headerMapTarget(int row, juce::Point<int> p) const;
    juce::Rectangle<int> heldLaneBox(const trackslayout::Slot& s) const {
        return {kStripW - 28, s.y + (s.h - 13) / 2, 14, 13};
    }
    bool overRepeatGrip(juce::Rectangle<int> clip, juce::Point<int> p) const {
        return p.y > clip.getBottom() - kFadeGrip && p.x > clip.getRight() - kFadeGrip
               && clip.getWidth() > 3 * kFadeGrip;
    }

    void paintField(juce::Graphics&);
    void paintTimeSelection(juce::Graphics&);
    void paintDropHint(juce::Graphics&);
    void paintRow(juce::Graphics&, int row);
    void paintRowHeader(juce::Graphics&, int row, int y);
    void paintAutoLane(juce::Graphics&, const trackslayout::Slot& slot);
    void paintPodHeader(juce::Graphics&, const trackslayout::Slot&);
    void paintBoxRow(juce::Graphics&, const trackslayout::Slot&);
    void paintBoxes(juce::Graphics&, int row);
    void paintFoldedLanes(juce::Graphics&, int row, juce::Rectangle<int> body);
    void paintLinePreview(juce::Graphics&);
    void paintRowDrag(juce::Graphics&);
    std::string trackPlaying(const std::string& instrument) const;
    std::vector<std::string> arrangedRows(const std::vector<std::string>& natural) const;
    bool storeRowOrder(const std::vector<std::string>& order);
    std::string newTrackAnchor() const;
    std::vector<roworder::Extent> rowExtents() const;
    void armRowDrag(int row, juce::Point<int> p);
    std::set<std::string> rowsRidingDrag() const;
    void dragRows(juce::Point<int> p);
    bool endRowDrag();
    bool cancelRowDrag();
    void paintPointSelection(juce::Graphics&);
    bool paintTapeTiles(juce::Graphics&, juce::Rectangle<int>, const ClipEditor::ClipInfo&);
    bool paintReelTiles(juce::Graphics&, juce::Rectangle<int>, const ClipEditor::ClipInfo&,
                        int depth = 0);
    void paintFramestrip(juce::Graphics&, juce::Rectangle<int> b,
                        const ClipEditor::ClipInfo& ci, juce::Colour ink);
    void paintWaveform(juce::Graphics&, juce::Rectangle<int> b, int clipLeft,
                       const ClipEditor::ClipInfo& ci, juce::Colour accent);
    void paintNotes(juce::Graphics&, juce::Rectangle<int> b, int clipLeft,
                    const std::string& node, const ClipEditor::ClipInfo& ci,
                    juce::Colour accent);
    struct Ghost { int repeatStart = 0; int from = 0; int to = 0; };
    std::vector<Ghost> ghostsOf(const std::string& node, const ClipEditor::ClipInfo& ci,
                                int fromTick, int toTick) const;
    void paintGhosts(juce::Graphics&, const std::string& node, const ClipEditor::ClipInfo& ci,
                     juce::Rectangle<int> clipRect, juce::Colour fill, juce::Colour ink);
    int ghostAt(int row, juce::Point<int> p, int& repeatStart) const;
    bool selectGhostOwner(int row, juce::Point<int> p);
    bool showGhostMenuAt(int row, juce::Point<int> p, juce::Point<int> screenPos);
    double clipSecondsAtX(const ClipEditor::ClipInfo& ci, int x) const;

    void mouseDownAt(const juce::MouseEvent&);
    bool mouseDownAutoLane(const juce::MouseEvent&, juce::Point<int> p);
    void mouseDownHeader(const juce::MouseEvent&, int row, juce::Point<int> p);
    void selectFromHeader(const juce::MouseEvent&, int row, juce::Point<int> p);
    void mouseDownBody(const juce::MouseEvent&, int row, juce::Point<int> p);
    bool mouseDownBoxRow(const juce::MouseEvent&, juce::Point<int> p);
    void mouseDragAt(const juce::MouseEvent&);
    void mouseUpAt(const juce::MouseEvent&);
    void mouseMoveAt(const juce::MouseEvent&);
    void mouseDoubleClickAt(const juce::MouseEvent&);
    bool applyToolAt(int row, juce::Point<int> p, bool alt);
    bool selectedClip(std::string& node, ClipEditor::ClipInfo& ci) const;

    void showBoxMenu(int bx, juce::Point<int> screen);
    void beginBoxDrag(int row, int bx, bool leftEdge, bool rightEdge, juce::Point<int> p);
    void replaceSpan(const std::string& node, const std::string& param, double from, double to,
                     std::vector<AutomationBreakpoint> add, bool openFrom = false);
    std::pair<double, double> laneRange(const std::string& node, const std::string& param) const;
    float laneYAtValue(const trackslayout::Slot& s, double v, double lo, double hi) const;
    double laneValueAtY(const trackslayout::Slot& s, int py, double lo, double hi) const;
    void editAutoPoint(const std::string& node, const std::string& param, int index,
                       juce::Point<int> screenAt);
    int pointIndexAtBeat(const std::string& node, const std::string& param, double beat) const;
    void addPointAtClick(const juce::MouseEvent& e, int slot);
    int autoPointAt(const trackslayout::Slot& s, const std::string& node,
                    const std::string& param, juce::Point<int> p) const;
    enum class AutoGrip { Value, RangeLo, RangeHi, RangeBoth, TriggerTime };
    bool isBlockLane(const std::string& node, const std::string& param) const;
    const std::vector<std::string>& blockLabels(const std::string& node, const std::string& param) const;
    void paintBlockLane(juce::Graphics&, const trackslayout::Slot&, const AutomationLane&);
    bool mouseDownBlockLane(const juce::MouseEvent&, int slot, juce::Point<int>);
    void dragBlockLane(const juce::MouseEvent&);
    void endBlockLane(const juce::MouseEvent&);
    void startBlockDrag();
    void blockMenuAt(int slot, juce::Point<int> p, juce::Point<int> screen);
    void showBlockMenu(juce::Point<int> screen, int slot, int block);
    std::vector<std::string> blockLaneCandidates(const std::string& node) const;
    juce::MouseCursor blockLaneCursor(const trackslayout::Slot&, juce::Point<int>) const;
    int segmentAt(const trackslayout::Slot&, const std::string& node,
                  const std::string& param, juce::Point<int>) const;
    AutoGrip nearerRangeEdge(const trackslayout::Slot&, const std::string& node,
                             const std::string& param, int index, juce::Point<int>) const;

    int clipAt(int row, juce::Point<int> p, bool& leftEdge, bool& rightEdge) const;
    enum class ClipHit { None, Body, EdgeL, EdgeR, FadeL, FadeR, CurveL, CurveR };
    ClipHit rowClipHit(int row, juce::Point<int>) const;
    juce::Rectangle<int> boxBounds(int row, const PerformanceBox& b) const;
    int boxAt(int row, juce::Point<int> p) const;
    int boxAt(int row, juce::Point<int> p, bool& leftEdge, bool& rightEdge) const;
    bool nodeHasMuteParam(const std::string& node) const;
    bool nodeMuted(const std::string& node) const;
    bool hasChannel(const std::string& node) const;
    void setNodeMuted(const std::string& node, bool muted);
    double takeStartBeat(const std::string& node) const;
    bool rowRecording(int row) const;

    void applyRepeatFill(int endTick);
    int placeAudioFile(const std::string& node, int atTick, const juce::File& f);
    int placeVideoFile(const std::string& node, int atTick, const juce::File& f);
    std::string dropTargetNode(int y, bool video);
    void dropPad(const std::string& pad, int index, juce::Point<int> at);
    void showClipMenu(int row, int clip, juce::Point<int> screenPos, int atTick);
    bool consolidateRange(int row, double& from, double& to) const;
    void consolidateRow(int row);
    void importAudioInto(const std::string& node, int atTick);
    void dragClipOut(const std::string& node);
    juce::Image clipChip(int row, const ClipEditor::ClipInfo& ci) const;
    juce::Rectangle<int> clipChipBounds(int row, const ClipEditor::ClipInfo& ci) const;
    bool leftForGood(juce::Point<int> p) const;

    const AutomationLane* laneOfSlot(const trackslayout::Slot&) const;
    bool tryBeginPointSelection(const juce::MouseEvent&, int slot, int hitPoint);
    void updatePointMarquee(juce::Point<int>);
    void dragSelectedPoints(const juce::MouseEvent&);
    bool deleteSelectedPoints();
    void clearPointSelection();
    void copySelectedPoints();
    bool pastePoints(double atBeat);
    bool pastePointsAt(int slot, double atBeat);
    std::vector<std::pair<int, std::set<int>>> selectedLanes() const;
    bool hasPointSelection() const { return !selectedLanes().empty() || (ptRange_.active && !rangeSlots_.empty()); }
    bool applyPointOp(PointOp op);
    void showPointMenu(juce::Point<int> screen, int slot, double atBeat);
    void paintSelectedPointsOf(juce::Graphics&, int slot, const std::set<int>& idx);

    class ClipItems : public timeline::ItemKind {
    public:
        explicit ClipItems(SongView& s) : song_(s) {}
        timeline::ItemRef::Kind kind() const override { return timeline::ItemRef::Kind::Clip; }
        std::vector<timeline::ItemRef> all(int row) const override;
        juce::Rectangle<int> bounds(const timeline::ItemRef&) const override;
        bool alive(const timeline::ItemRef&) const override;
        void remove(const std::vector<timeline::ItemRef>&) override;
        void duplicateAfter(const std::vector<timeline::ItemRef>&) override;
        int merge(const std::vector<timeline::ItemRef>&) override;
    private:
        SongView& song_;
    };
    class BoxItems : public timeline::ItemKind {
    public:
        explicit BoxItems(SongView& s) : song_(s) {}
        timeline::ItemRef::Kind kind() const override { return timeline::ItemRef::Kind::Box; }
        std::vector<timeline::ItemRef> all(int row) const override;
        juce::Rectangle<int> bounds(const timeline::ItemRef&) const override;
        bool alive(const timeline::ItemRef&) const override;
        void remove(const std::vector<timeline::ItemRef>&) override;
        void duplicateAfter(const std::vector<timeline::ItemRef>&) override;
        int merge(const std::vector<timeline::ItemRef>&) override;
    private:
        SongView& song_;
    };
    class BlockItems : public timeline::ItemKind {
    public:
        explicit BlockItems(SongView& s) : song_(s) {}
        timeline::ItemRef::Kind kind() const override { return timeline::ItemRef::Kind::Block; }
        std::vector<timeline::ItemRef> all(int row) const override;
        juce::Rectangle<int> bounds(const timeline::ItemRef&) const override;
        bool alive(const timeline::ItemRef&) const override;
        void remove(const std::vector<timeline::ItemRef>&) override;
        void duplicateAfter(const std::vector<timeline::ItemRef>&) override;
        int merge(const std::vector<timeline::ItemRef>&) override;
    private:
        SongView& song_;
    };
    struct BlockRide {
        int row = -1;
        std::string node, param;
        std::vector<AutomationBreakpoint> before;
        std::vector<double> starts;
    };
    std::array<timeline::ItemKind*, 3> kinds() { return {&clipItems_, &boxItems_, &blockItems_}; }
    timeline::ItemRef blockRef(int row, const std::string& lane, double start) const;
    int faceplateOf(const std::string& node, const std::string& param) const;
    static bool samePoints(const std::vector<AutomationBreakpoint>& a, const std::vector<AutomationBreakpoint>& b);
    static double blockStartOf(const timeline::ItemRef& r);
    std::vector<BlockRide> selectedBlockLanes() const;
    void rideSelectedBlocks(double deltaBeats, bool copy);
    void endBlockRide();
    bool setSelectedBlocksBank(const std::string& label, int value);
    bool bankKey(const juce::KeyPress& k);
    void pruneBlockSelection();
    void pickBlock(int slot, double start, const juce::ModifierKeys& mods);
    timeline::ItemRef clipRef(int row, int clipOrdinal) const;
    timeline::ItemRef boxRef(int row, int box) const { return {timeline::ItemRef::Kind::Box, row, box}; }
    bool selected(const timeline::ItemRef& r) const { return sel_.count(r) != 0; }
    bool clipSelected(int row, int id) const { return selected({timeline::ItemRef::Kind::Clip, row, id}); }
    bool boxSelected(int box) const;
    int selectedClipsN() const;
    int selectedBoxesN() const;
    void toggleSelected(const timeline::ItemRef& r);
    bool extendSelectionTo(int row, int clip);
    void clearSelection() { sel_.clear(); }
    std::vector<timeline::ItemRef> selectedOf(timeline::ItemRef::Kind k) const;
    void marqueeSelect(juce::Rectangle<int> area);
    bool deleteSelection();
    bool duplicateSelection();
    int mergeSelection();
    juce::String mergeRefusal() const;
    void selectAll();
    void updateClipMarquee(juce::Point<int> p);
    std::vector<std::pair<int, int>> selectedClipList() const;
    void copySelectedClips();
    bool pasteClips(int atTick, int atRow);
    bool duplicateSelectedClips();
    int beginClipMove(int row, int clip, bool duplicate);
    bool duplicateOnceMoved(juce::Point<int> p);
    void pickWithAlt(int row, int clip);
    void beginGroupMove();
    void endGroupMove();
    bool boxRidesDrag(int box) const;
    double groupMoveFloorBeats() const;
    void keepOnlyClipsOutOfSelection();
    bool rowShiftFits(int deltaRows);
    void moveSelection(int deltaTicks, int deltaRows);
    void restoreClipMove();
    void syncTimeSelection();
    int selectionSpanTicks() const;
    void selectClip(int row, int clip) {
        selClipRow_ = row; selClip_ = clip; selBox_ = -1;
        ctx_.liveTargetsChanged();
    }
    void clearClipSel() { selClipRow_ = selClip_ = -1; ctx_.liveTargetsChanged(); }

    Context& ctx_;
    TimelineView& view_;
    std::vector<std::string> rows_;
    std::set<std::string> arrangeable_;
    std::set<std::string> expanded_;
    std::map<std::string, unsigned> inputSeen_;
    std::map<std::string, double> inputLitAt_;
    std::map<std::string, trackmeter::Ballistics> meters_;
    double meterAt_ = 0.0;
    std::set<std::string> collapsedPods_;
    std::vector<trackslayout::Slot> slots_;
    int rowH_ = kRowHDefault;
    std::unique_ptr<juce::FileChooser> chooser_;
    juce::Point<int> hover_;
    bool dropHot_ = false;

    std::string boxNode_;
    bool boxWasExpanded_ = false;
    double boxPpb_ = 12.0, boxScroll_ = 0.0;
    int boxLaneH_ = kLaneH;
    int lineSlot_ = -1;
    double lineBeat0_ = 0.0, lineVal0_ = 0.0, lineBeat1_ = 0.0, lineVal1_ = 0.0;
    double pencilLast_ = -1.0, lastPencilVal_ = 0.0;

    int repeatSrcId_ = 0, repeatStart_ = 0, repeatLen_ = 0;
    std::vector<int> repeatIds_;

    int selPtSlot_ = -1;
    std::set<int> selPts_;
    std::map<int, std::set<int>> sidePts_;
    struct PointRange { double from = 0.0, to = 0.0; bool active = false; };
    PointRange ptRange_, ptRange0_;
    std::set<int> rangeSlots_;
    double pointClipboardSpan_ = 0.0;
    std::map<int, std::vector<AutomationBreakpoint>> sideBase_;
    std::map<int, std::set<int>> sidePts0_;
    juce::Rectangle<int> ptMarquee_;
    juce::Point<int> marqueeAnchor_;
    std::vector<AutomationBreakpoint> groupBase_;
    std::set<int> groupSel0_;
    double groupBeat0_ = 0.0, groupVal0_ = 0.0;
    int hoverPtSlot_ = -1, hoverPt_ = -1;
    struct PointCopy { double beat, value, valueMax, curve; std::string param; };
    std::vector<PointCopy> pointClipboard_;
    std::set<std::string> selTracks_;
    struct RowDrag {
        bool armed = false, live = false;
        std::string node;
        int downY = 0, before = 0;
    };
    RowDrag rowDrag_;

    enum class Drag { None, ClipMove, ClipResizeL, ClipResizeR, ClipCreate,
                      ClipFadeL, ClipFadeR, ClipFadeCurveL, ClipFadeCurveR, ClipRepeat, ClipMarquee, PointMarquee,
                      PointGroup, Curve, BoxMove, BoxTrimL, BoxTrimR, Pencil, Line };
    Drag drag_ = Drag::None;
    std::optional<PatternSyncHold> dragSync_;
    int dragRow_ = -1, dragClip_ = -1;
    int dragGrabTicks_ = 0;
    int dragOriginTick_ = 0;
    std::string dragOriginNode_;
    bool dragDuplicated_ = false, extDrag_ = false;
    bool duplicatePending_ = false;
    juce::Point<int> dragDownAt_;
    std::optional<timeline::ItemRef> altDrop_;
    int dragAutoSlot_ = -1, dragAutoPoint_ = -1;
    std::string dragAutoNode_, dragAutoParam_;
    AutoGrip dragAutoGrip_ = AutoGrip::Value;
    BlockGesture block_;
    int dragCurveIndex_ = -1;
    double dragCurve0_ = 0.0;
    int dragCurveY0_ = 0;

    int selClipRow_ = -1, selClip_ = -1;
    std::set<timeline::ItemRef> sel_;
    ClipItems clipItems_{*this};
    BoxItems boxItems_{*this};
    BlockItems blockItems_{*this};
    std::vector<BlockRide> blockRides_;
    double blockRideDelta_ = 0.0;
    bool blockRideCopy_ = false;
    juce::Rectangle<int> clipMarquee_;
    struct ClipCopy { int row = 0; int startTick = 0; PatternChannel data; };
    std::vector<ClipCopy> clipboard_;
    int clipboardSpan_ = 0;
    int clipboardRow_ = -1;
    int clipboardTick_ = -1;
    int pasteTickFor(int atTick, int atRow) const {
        const bool ontoSource = atRow == clipboardRow_ && atTick == clipboardTick_;
        return ontoSource ? atTick + clipboardSpan_ : atTick;
    }
    struct ClipMove { int row = 0, curRow = 0, id = 0, startTick = 0; };
    std::vector<ClipMove> moveBase_;
    int moveGrabRow_ = -1, moveGrabId_ = 0;

    int selBox_ = -1, dragBox_ = -1;
    bool groupMove_ = false;
    double boxAnchor_ = 0.0, boxDragDelta_ = 0.0;
    double boxTrimL_ = 0.0, boxTrimR_ = 0.0;
    double boxOrigS_ = 0.0, boxOrigE_ = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SongView)
};

}

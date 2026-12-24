// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/bricks/LaunchGridBrick.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/app/AppPaths.h"
#include "gui/app/FreeWindow.h"
#include "gui/bricks/LoopEditView.h"
#include "gui/common/AskText.h"
#include "gui/common/Localisation.h"
#include "gui/editor/AutomateMenu.h"
#include "gui/style/HandCursors.h"

namespace hum {

namespace {

constexpr int kBlinkTicks = 6;
constexpr int kPickUpDistance = 5;

enum MenuItem {
    kChooseFiles = kAutomateMenuFirstOwnId,
    kEditLoop,
    kClear,
    kDoubleTempo,
    kHalveTempo,
    kTypeTempo,
    kHeardTempo,
    kMasterTempo
};

std::vector<std::string> filesInFolder(const std::string& dir) {
    std::vector<std::string> out;
    for (const auto& f : fileAt(dir).findChildFiles(juce::File::findFiles, false)) out.push_back(pathOf(f));
    return out;
}

}

LaunchGridBrick::LaunchGridBrick(BrickHost& host, std::string organism, const Bindings& bound)
    : PolledBrick(host, organism, 2), media_(host),
      model_(host, organism,
             {bound(bind::kFilePrefix), bound(bind::kTempoPrefix), bound(bind::kLaunchPrefix), bound(bind::kRowPrefix),
              bound(bind::kLoopStartPrefix), bound(bind::kLoopBeatsPrefix), bound(bind::kTempoClipPrefix),
              bound(bind::kStopRowPrefix), bound(bind::kStopColumnPrefix)},
             media_, filesInFolder) {}

LaunchGridBrick::~LaunchGridBrick() = default;

void LaunchGridBrick::openLoop(int row, int col) {
    auto slot = model_.loopSlot(row, col);
    if (slot.file.empty()) return;
    const auto title = tr("loop-edit.window", "Loop: {file}", {{"file", juce::String(model_.label(row, col))}});
    loopWindow_ = std::make_unique<FreeWindow>(title, new LoopEditView(host_, std::move(slot)));
    loopWindow_->onClose = [this] { loopWindow_.reset(); };
    clickableAboveAnyModal(*loopWindow_);
}

std::vector<std::string> LaunchGridBrick::pathsOf(const juce::StringArray& files) {
    std::vector<std::string> out;
    for (const auto& f : files) out.push_back(pathOf(juce::File(f)));
    return out;
}

juce::Rectangle<float> LaunchGridBrick::gridArea() const {
    return getLocalBounds().toFloat().withTrimmedTop((float) (kStrip + kGap)).withTrimmedBottom((float) (kStopRow + kGap));
}

float LaunchGridBrick::rowHeight() const {
    const int rows = model_.rows();
    return (gridArea().getHeight() - (float) (kGap * (rows - 1))) / (float) rows;
}

juce::Rectangle<float> LaunchGridBrick::cellBounds(int row, int col) const {
    const auto area = gridArea();
    const int cols = model_.columns();
    const float w = (area.getWidth() - (float) kRowButton - (float) (kGap * cols)) / (float) cols;
    const float h = rowHeight();
    return {area.getX() + (float) col * (w + (float) kGap), area.getY() + (float) row * (h + (float) kGap), w, h};
}

juce::Rectangle<float> LaunchGridBrick::rowBounds(int row) const {
    const auto first = cellBounds(row, 0);
    const float stop = model_.rowsStop() ? rowStopBounds(row).getWidth() + (float) kGap : 0.0f;
    return {gridArea().getRight() - (float) kRowButton, first.getY(), (float) kRowButton - stop, first.getHeight()};
}

juce::Rectangle<float> LaunchGridBrick::rowStopBounds(int row) const {
    if (!model_.rowsStop()) return {};
    const auto first = cellBounds(row, 0);
    const float w = std::min((float) kRowStop, first.getHeight());
    return {gridArea().getRight() - w, first.getY(), w, first.getHeight()};
}

juce::Rectangle<float> LaunchGridBrick::stopBounds(int col) const {
    const auto cell = cellBounds(0, col);
    return {cell.getX(), (float) getHeight() - (float) kStopRow, cell.getWidth(), (float) kStopRow};
}

LaunchGridBrick::Hit LaunchGridBrick::hitAt(juce::Point<int> p) const {
    const auto at = p.toFloat();
    for (int c = 0; c < model_.columns(); ++c)
        if (stopBounds(c).contains(at)) return {-1, c, false, true};
    for (int r = 0; r < model_.rows(); ++r) {
        if (rowStopBounds(r).contains(at)) return {r, 0, false, false, true};
        if (rowBounds(r).contains(at)) return {r, 0, true};
        for (int c = 0; c < model_.columns(); ++c)
            if (cellBounds(r, c).contains(at)) return {r, c, false};
    }
    return {};
}

void LaunchGridBrick::poll() {
    if (++blinkTicks_ >= kBlinkTicks) {
        blinkTicks_ = 0;
        blink_ = !blink_;
    }
    repaint();
}

void LaunchGridBrick::mouseDown(const juce::MouseEvent& e) {
    carry_ = {};
    const auto hit = hitAt(e.getPosition());
    if (!hit.valid()) return;
    auto* grid = model_.grid();
    if (hit.stop) {
        if (e.mods.isPopupMenu()) {
            if (const auto param = model_.stopColumnParam(hit.col); !param.empty())
                showAutomateMenu(host_, name_, param, e.getScreenPosition(), [this] { repaint(); }, true);
        } else if (grid != nullptr) launch::stopColumn(*grid, hit.col);
        return;
    }
    if (hit.rowStop) {
        if (e.mods.isPopupMenu())
            showAutomateMenu(host_, name_, model_.stopRowParam(hit.row), e.getScreenPosition(), [this] { repaint(); },
                             true);
        else if (grid != nullptr) launch::stopRow(*grid, hit.row);
        return;
    }
    if (e.mods.isPopupMenu()) {
        cellMenu(hit, e.getScreenPosition());
        return;
    }
    const bool loaded = hit.rowButton ? model_.rowLoaded(hit.row) : !model_.file(hit.row, hit.col).empty();
    if (!loaded) choose(hit);
    else if (grid == nullptr) return;
    else if (hit.rowButton) grid->pressRow(hit.row);
    else pickUp(hit, e.getPosition(), *grid);
}

void LaunchGridBrick::pickUp(const Hit& hit, juce::Point<int> at, LaunchGrid& grid) {
    carry_ = {hit, at, at, host_.isPlaying(), false};
    if (carry_.pressed) grid.pressCell(hit.row, hit.col);
}

LaunchGridBrick::Hit LaunchGridBrick::landingAt(juce::Point<int> p) const {
    const auto to = hitAt(p);
    return to.slot() && model_.canMove(carry_.from.row, carry_.from.col, to.row, to.col) ? to : Hit{};
}

void LaunchGridBrick::mouseDrag(const juce::MouseEvent& e) {
    if (!carry_.from.valid()) return;
    if (!carry_.moving) {
        if (e.getDistanceFromDragStart() < kPickUpDistance) return;
        carry_.moving = true;
        if (auto* grid = model_.grid(); grid != nullptr && carry_.pressed)
            launch::withdrawCell(*grid, carry_.from.row, carry_.from.col);
        carry_.pressed = false;
    }
    carry_.at = e.getPosition();
    hover_ = landingAt(carry_.at);
    setMouseCursor(e.mods.isAltDown() ? juce::MouseCursor::CopyingCursor : grabbingHandCursor());
    repaint();
}

void LaunchGridBrick::mouseUp(const juce::MouseEvent& e) {
    const auto carried = std::exchange(carry_, {});
    if (!carried.from.valid()) return;
    if (carried.moving) {
        const auto to = std::exchange(hover_, {});
        if (to.valid()) model_.move(carried.from.row, carried.from.col, to.row, to.col, e.mods.isAltDown());
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        repaint();
        return;
    }
    if (auto* grid = model_.grid(); grid != nullptr && !carried.pressed) grid->pressCell(carried.from.row, carried.from.col);
}

void LaunchGridBrick::mouseMove(const juce::MouseEvent& e) {
    const auto hit = hitAt(e.getPosition());
    setMouseCursor(hit.valid() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (hit == pointer_) return;
    pointer_ = hit;
    repaint();
}

void LaunchGridBrick::mouseExit(const juce::MouseEvent&) {
    pointer_ = {};
    repaint();
}

void LaunchGridBrick::cellMenu(const Hit& hit, juce::Point<int> at) {
    juce::PopupMenu m;
    m.addItem(kChooseFiles, tr("launch-grid.choose-files", "Choose sound files..."));
    if (!hit.rowButton && model_.loopEditable() && !model_.file(hit.row, hit.col).empty())
        m.addItem(kEditLoop, tr("launch-grid.edit-loop", "Edit loop..."));
    if (hit.rowButton) m.addItem(kClear, tr("launch-grid.clear-row", "Clear row"), model_.rowLoaded(hit.row));
    else m.addItem(kClear, tr("launch-grid.clear-part", "Clear part"), !model_.file(hit.row, hit.col).empty());
    if (!hit.rowButton && model_.masterEditable() && !model_.file(hit.row, hit.col).empty()) {
        const bool master = model_.masterClip(hit.row) == hit.col;
        m.addItem(kMasterTempo, tr("launch-grid.master-tempo", "Master Tempo"), !master || model_.masterPicked(hit.row),
                  master);
    }
    if (hit.rowButton && model_.tempoEditable() && model_.rowLoaded(hit.row)) addTempoItems(m, hit.row);
    auto picked = [this, hit](int r) {
        if (r == kChooseFiles) choose(hit);
        else if (r == kEditLoop) openLoop(hit.row, hit.col);
        else if (r == kClear && hit.rowButton) model_.clearRow(hit.row);
        else if (r == kClear) model_.clear(hit.row, hit.col);
        else if (r == kDoubleTempo) model_.scaleTempo(hit.row, 2.0);
        else if (r == kHalveTempo) model_.scaleTempo(hit.row, 0.5);
        else if (r == kTypeTempo) askTempo(hit.row);
        else if (r == kHeardTempo) model_.useHeardTempo(hit.row);
        else if (r == kMasterTempo) model_.setMasterClip(hit.row, hit.col);
    };
    const auto trigger = hit.rowButton ? model_.rowParam(hit.row) : model_.playParam(hit.row, hit.col);
    if (trigger.empty()) {
        m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({at.x, at.y, 1, 1}), picked);
        return;
    }
    showAutomateMenu(host_, name_, trigger, at, [this] { repaint(); }, true, {}, std::move(m), picked);
}

void LaunchGridBrick::addTempoItems(juce::PopupMenu& m, int row) {
    auto bpmText = [](double bpm) { return juce::String(bpm, bpm == std::round(bpm) ? 0 : 1); };
    m.addSeparator();
    m.addItem(kDoubleTempo, tr("launch-grid.double-tempo", "Double the tempo, to {bpm} BPM",
                               {{"bpm", bpmText(model_.scaledTempo(row, 2.0))}}),
              model_.canScaleTempo(row, 2.0));
    m.addItem(kHalveTempo, tr("launch-grid.halve-tempo", "Halve the tempo, to {bpm} BPM",
                              {{"bpm", bpmText(model_.scaledTempo(row, 0.5))}}),
              model_.canScaleTempo(row, 0.5));
    m.addItem(kTypeTempo, tr("launch-grid.type-tempo", "Set the tempo..."));
    m.addItem(kHeardTempo, tr("launch-grid.detected-tempo", "Use the detected tempo"), model_.typedTempo(row) > 0.0);
}

void LaunchGridBrick::askTempo(int row) {
    const double now = model_.tempo(row);
    askText(this, tr("launch-grid.row-tempo-title", "Row Tempo"),
            tr("launch-grid.row-tempo-prompt", "Beats per minute for this row"),
            now > 0.0 ? juce::String(now, now == std::round(now) ? 0 : 2) : juce::String(),
            [this, row](const std::string& text) { model_.typeTempo(row, text); });
}

void LaunchGridBrick::choose(const Hit& hit) {
    const int col = hit.rowButton ? 0 : hit.col;
    picker_.pick(model_.request(hit.row, col), [this, hit, col](const std::vector<std::string>& paths) {
        if (paths.empty()) return;
        media_.rememberFolder("Sounds", paths.front());
        model_.dropOnCell(hit.row, col, paths);
    });
}

bool LaunchGridBrick::isInterestedInFileDrag(const juce::StringArray& files) {
    return std::any_of(files.begin(), files.end(), [this](const juce::String& f) { return model_.accepts(pathOf(juce::File(f))); });
}

void LaunchGridBrick::fileDragMove(const juce::StringArray&, int x, int y) {
    auto hit = hitAt({x, y});
    if (hit.stop || hit.rowStop) hit = {};
    if (hit == hover_) return;
    hover_ = hit;
    repaint();
}

void LaunchGridBrick::fileDragExit(const juce::StringArray&) {
    hover_ = {};
    repaint();
}

void LaunchGridBrick::filesDropped(const juce::StringArray& files, int x, int y) {
    hover_ = {};
    const auto hit = hitAt({x, y});
    if (!hit.valid() || hit.stop || hit.rowStop) return;
    if (hit.rowButton) model_.dropOnRow(hit.row, pathsOf(files));
    else model_.dropOnCell(hit.row, hit.col, pathsOf(files));
    repaint();
}

}

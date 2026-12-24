// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/editor/grids/LaunchGridModel.h"

#include <algorithm>
#include <cstddef>

#include "gui/editor/ControlModel.h"
#include "hum/Number.h"

namespace hum::launch {

namespace {

int rowWhere(const LaunchGrid& grid, bool (*wanted)(const LaunchGrid::Row&)) {
    for (int r = 0; r < grid.launchRows(); ++r)
        if (wanted(grid.launchRow(r))) return r;
    return -1;
}

}

StripNote stripNote(const LaunchGrid& grid) {
    const int coming = rowWhere(grid, [](const LaunchGrid::Row& r) { return r.coming; });
    if (grid.launchGlide() < 1.0) {
        const int leading = rowWhere(grid, [](const LaunchGrid::Row& r) { return r.fit == LaunchGrid::Fit::Leading; });
        const int target = coming >= 0 ? coming : leading;
        if (target >= 0) return {StripNote::Kind::Moving, target, grid.launchRow(target).bpm};
    }
    if (coming >= 0) return {StripNote::Kind::Coming, coming, grid.launchRow(coming).bpm};
    return {};
}

int playingRowIn(const LaunchGrid& grid, int col) {
    for (int r = 0; r < grid.launchRows(); ++r)
        if (grid.launchCell(r, col) == LaunchGrid::Cell::Playing) return r;
    return -1;
}

bool withdrawCell(LaunchGrid& grid, int row, int col) {
    auto* withdraw = dynamic_cast<LaunchWithdraw*>(&grid);
    if (withdraw == nullptr) return false;
    withdraw->withdrawCell(row, col);
    return true;
}

bool stopRow(LaunchGrid& grid, int row) {
    auto* stops = dynamic_cast<LaunchStops*>(&grid);
    if (stops == nullptr) return false;
    stops->stopRow(row);
    return true;
}

bool stopColumn(LaunchGrid& grid, int col) {
    if (auto* stops = dynamic_cast<LaunchStops*>(&grid)) {
        stops->stopColumn(col);
        return true;
    }
    const int row = playingRowIn(grid, col);
    if (row < 0) return false;
    grid.pressCell(row, col);
    return true;
}

int LaunchGridModel::rows() const {
    const auto* g = grid();
    return g != nullptr ? g->launchRows() : kFallbackRows;
}

int LaunchGridModel::columns() const {
    const auto* g = grid();
    return g != nullptr ? g->launchColumns() : kFallbackColumns;
}

bool LaunchGridModel::empty() const {
    for (int r = 0; r < rows(); ++r)
        if (rowLoaded(r)) return false;
    return true;
}

double LaunchGridModel::typedTempo(int row) const {
    return tempoEditable() ? host_.liveParamValue(organism_, tempoParam(row)) : 0.0;
}

double LaunchGridModel::tempo(int row) const {
    if (const double typed = typedTempo(row); typed > 0.0) return typed;
    const auto* g = grid();
    return g != nullptr && row >= 0 && row < g->launchRows() ? g->launchRow(row).bpm : 0.0;
}

double LaunchGridModel::scaledTempo(int row, double factor) const { return tempo(row) * factor; }

bool LaunchGridModel::canScaleTempo(int row, double factor) const {
    const double to = scaledTempo(row, factor);
    return tempoEditable() && to > 0.0 && to <= control::highestValue(host_, organism_, tempoParam(row));
}

void LaunchGridModel::scaleTempo(int row, double factor) {
    if (canScaleTempo(row, factor)) setTempo(row, scaledTempo(row, factor));
}

bool LaunchGridModel::typeTempo(int row, const std::string& text) {
    std::string dotted = text;
    std::replace(dotted.begin(), dotted.end(), ',', '.');
    const char* start = dotted.c_str();
    const char* end = start;
    const double bpm = scanDouble(start, &end);
    if (!tempoEditable() || end == start || bpm <= 0.0 || bpm > control::highestValue(host_, organism_, tempoParam(row)))
        return false;
    setTempo(row, bpm);
    return true;
}

void LaunchGridModel::useHeardTempo(int row) {
    if (typedTempo(row) > 0.0) setTempo(row, 0.0);
}

int LaunchGridModel::masterClip(int row) const {
    const int picked = masterEditable() ? (int) host_.liveParamValue(organism_, names_.tempoClip + std::to_string(row + 1)) - 1 : -1;
    if (picked >= 0 && picked < columns() && !file(row, picked).empty()) return picked;
    for (int c = 0; c < columns(); ++c)
        if (!file(row, c).empty()) return c;
    return -1;
}

bool LaunchGridModel::masterPicked(int row) const {
    const int picked = masterEditable() ? (int) host_.liveParamValue(organism_, names_.tempoClip + std::to_string(row + 1)) - 1 : -1;
    return picked >= 0 && picked == masterClip(row);
}

void LaunchGridModel::setMasterClip(int row, int col) {
    if (!masterEditable() || !onGrid(row, col) || file(row, col).empty()) return;
    const bool unpick = masterPicked(row) && masterClip(row) == col;
    host_.beginUndoGroup();
    host_.pushUndo();
    host_.setParam(organism_, names_.tempoClip + std::to_string(row + 1), unpick ? 0.0 : (double) (col + 1));
    if (tempoEditable()) host_.setParam(organism_, tempoParam(row), 0.0);
    host_.endUndoGroup();
}

void LaunchGridModel::setTempo(int row, double bpm) {
    host_.pushUndo();
    host_.setParam(organism_, tempoParam(row), bpm);
}

std::string LaunchGridModel::slotName(const std::string& prefix, int row, int col) const {
    return prefix.empty() ? std::string() : prefix + std::to_string(row + 1) + std::to_string(col + 1);
}

std::string LaunchGridModel::fileParam(int row, int col) const { return slotName(names_.file, row, col); }

LoopSlot LaunchGridModel::loopSlot(int row, int col) const {
    if (!loopEditable()) return {};
    return {organism_, file(row, col), slotName(names_.loopStart, row, col), slotName(names_.loopBeats, row, col),
            tempoParam(row), row, col};
}

std::string LaunchGridModel::playParam(int row, int col) const { return slotName(names_.play, row, col); }

std::string LaunchGridModel::stopRowParam(int row) const {
    return names_.stopRow.empty() ? std::string() : names_.stopRow + std::to_string(row + 1);
}

std::string LaunchGridModel::stopColumnParam(int col) const {
    return names_.stopColumn.empty() ? std::string() : names_.stopColumn + std::to_string(col + 1);
}

std::string LaunchGridModel::rowParam(int row) const {
    return names_.row.empty() ? std::string() : names_.row + std::to_string(row + 1);
}

bool LaunchGridModel::rowLoaded(int row) const {
    for (int c = 0; c < columns(); ++c)
        if (!file(row, c).empty()) return true;
    return false;
}

bool LaunchGridModel::isSound(const std::string& path) const {
    return files::matchesPatterns(files::fileNameOf(path), media_.audioPatterns());
}

bool LaunchGridModel::accepts(const std::string& path) const {
    return media_.isDirectory(path) || isSound(path);
}

std::vector<std::string> LaunchGridModel::soundsIn(const std::vector<std::string>& paths) const {
    std::vector<std::string> out;
    for (const auto& p : paths) {
        if (media_.isDirectory(p)) {
            auto inside = list_ ? list_(p) : std::vector<std::string>{};
            std::sort(inside.begin(), inside.end());
            for (const auto& f : inside)
                if (isSound(f)) out.push_back(f);
        } else if (isSound(p)) {
            out.push_back(p);
        }
    }
    return out;
}

void LaunchGridModel::place(int row, int col, const std::string& path) {
    if (!onGrid(row, col)) return;
    host_.pushUndo();
    write(row, col, {path});
}

LaunchGridModel::Clip LaunchGridModel::clipAt(int row, int col) const {
    Clip clip{file(row, col)};
    if (loopEditable()) {
        clip.loopStart = host_.liveParamValue(organism_, slotName(names_.loopStart, row, col));
        clip.loopBeats = host_.liveParamValue(organism_, slotName(names_.loopBeats, row, col));
    }
    return clip;
}

void LaunchGridModel::write(int row, int col, const Clip& clip) {
    host_.setParamText(organism_, fileParam(row, col), clip.file);
    if (!loopEditable()) return;
    host_.setParam(organism_, slotName(names_.loopStart, row, col), clip.loopStart);
    host_.setParam(organism_, slotName(names_.loopBeats, row, col), clip.loopBeats);
}

bool LaunchGridModel::canMove(int fromRow, int fromCol, int toRow, int toCol) const {
    return onGrid(fromRow, fromCol) && onGrid(toRow, toCol) && (fromRow != toRow || fromCol != toCol) &&
           !file(fromRow, fromCol).empty();
}

void LaunchGridModel::move(int fromRow, int fromCol, int toRow, int toCol, bool copy) {
    if (!canMove(fromRow, fromCol, toRow, toCol)) return;
    const auto arriving = clipAt(fromRow, fromCol);
    const auto leaving = clipAt(toRow, toCol);
    host_.beginUndoGroup();
    host_.pushUndo();
    write(toRow, toCol, arriving);
    if (!copy) write(fromRow, fromCol, leaving);
    host_.endUndoGroup();
}

void LaunchGridModel::dropOnCell(int row, int col, const std::vector<std::string>& paths) {
    const auto sounds = soundsIn(paths);
    if (sounds.empty()) return;
    host_.beginUndoGroup();
    for (std::size_t i = 0; i < sounds.size() && col + (int) i < columns(); ++i) place(row, col + (int) i, sounds[i]);
    host_.endUndoGroup();
}

void LaunchGridModel::dropOnRow(int row, const std::vector<std::string>& paths) {
    host_.beginUndoGroup();
    int at = row;
    for (const auto& p : paths) {
        if (at >= rows()) break;
        const auto sounds = soundsIn({p});
        if (sounds.empty()) continue;
        for (int c = 0; c < columns(); ++c)
            place(at, c, c < (int) sounds.size() ? sounds[(std::size_t) c] : std::string());
        ++at;
    }
    host_.endUndoGroup();
}

void LaunchGridModel::clear(int row, int col) { place(row, col, {}); }

void LaunchGridModel::clearRow(int row) {
    host_.beginUndoGroup();
    for (int c = 0; c < columns(); ++c)
        if (!file(row, c).empty()) place(row, c, {});
    host_.endUndoGroup();
}

files::FilePick LaunchGridModel::request(int row, int col) const {
    files::FilePick pick;
    pick.title = say(host_, kChooseStems);
    const auto cur = file(row, col);
    pick.startDir = !cur.empty() ? files::parentOf(cur) : media_.lastFolder("Sounds");
    if (pick.startDir.empty()) pick.startDir = media_.musicDir();
    pick.patterns = media_.audioPatterns();
    pick.multiple = true;
    pick.current = cur;
    return pick;
}

}

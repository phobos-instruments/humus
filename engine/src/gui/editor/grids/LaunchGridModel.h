// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "gui/editor/Words.h"
#include "gui/editor/files/FilePick.h"
#include "gui/editor/files/MediaLibrary.h"
#include "gui/editor/grids/LoopEditModel.h"
#include "gui/host/BrickHost.h"
#include "hum/Organism.h"
#include "hum/caps/Launch.h"

namespace hum::launch {

inline constexpr Words kChooseStems{"launch-grid.choose-stems", "Choose sound files for this song"};
inline constexpr int kFallbackRows = 8;
inline constexpr int kFallbackColumns = 8;

struct StripNote {
    enum class Kind { None, Moving, Coming };
    Kind kind = Kind::None;
    int song = -1;
    double bpm = 0.0;
};

StripNote stripNote(const LaunchGrid& grid);
int playingRowIn(const LaunchGrid& grid, int col);
bool stopColumn(LaunchGrid& grid, int col);
bool withdrawCell(LaunchGrid& grid, int row, int col);
bool stopRow(LaunchGrid& grid, int row);

struct Prefixes {
    std::string file, tempo, play, row, loopStart, loopBeats, tempoClip, stopRow, stopColumn;
};

class LaunchGridModel {
public:
    using ListFolder = std::function<std::vector<std::string>(const std::string& dir)>;

    LaunchGridModel(BrickHost& host, std::string organism, Prefixes prefixes, files::MediaLibrary& media,
                    ListFolder list)
        : host_(host), organism_(std::move(organism)), names_(std::move(prefixes)), media_(media),
          list_(std::move(list)) {}

    LaunchGrid* grid() const { return dynamic_cast<LaunchGrid*>(host_.liveOrganism(organism_)); }
    int rows() const;
    int columns() const;

    std::string fileParam(int row, int col) const;
    std::string playParam(int row, int col) const;
    std::string rowParam(int row) const;
    std::string stopRowParam(int row) const;
    bool rowsStop() const { return !names_.stopRow.empty(); }
    std::string stopColumnParam(int col) const;
    std::string file(int row, int col) const { return host_.liveParamText(organism_, fileParam(row, col)); }
    std::string label(int row, int col) const { return files::stemOf(file(row, col)); }
    bool rowLoaded(int row) const;
    bool empty() const;

    bool accepts(const std::string& path) const;
    void dropOnCell(int row, int col, const std::vector<std::string>& paths);
    void dropOnRow(int row, const std::vector<std::string>& paths);
    void clear(int row, int col);
    void clearRow(int row);
    bool canMove(int fromRow, int fromCol, int toRow, int toCol) const;
    void move(int fromRow, int fromCol, int toRow, int toCol, bool copy);
    files::FilePick request(int row, int col) const;

    bool tempoEditable() const { return !names_.tempo.empty(); }
    std::string tempoParam(int row) const { return names_.tempo + std::to_string(row + 1); }
    bool loopEditable() const { return tempoEditable() && !names_.loopStart.empty() && !names_.loopBeats.empty(); }
    LoopSlot loopSlot(int row, int col) const;
    double typedTempo(int row) const;
    double tempo(int row) const;
    double scaledTempo(int row, double factor) const;
    bool canScaleTempo(int row, double factor) const;
    void scaleTempo(int row, double factor);
    bool typeTempo(int row, const std::string& text);
    void useHeardTempo(int row);
    bool masterEditable() const { return !names_.tempoClip.empty(); }
    int masterClip(int row) const;
    bool masterPicked(int row) const;
    void setMasterClip(int row, int col);

    std::vector<std::string> soundsIn(const std::vector<std::string>& paths) const;

private:
    struct Clip {
        std::string file;
        double loopStart = 0.0, loopBeats = 0.0;
    };
    Clip clipAt(int row, int col) const;
    void write(int row, int col, const Clip& clip);
    bool onGrid(int row, int col) const { return row >= 0 && row < rows() && col >= 0 && col < columns(); }
    void place(int row, int col, const std::string& path);
    bool isSound(const std::string& path) const;
    void setTempo(int row, double bpm);
    std::string slotName(const std::string& prefix, int row, int col) const;

    BrickHost& host_;
    std::string organism_;
    Prefixes names_;
    files::MediaLibrary& media_;
    ListFolder list_;
};

}

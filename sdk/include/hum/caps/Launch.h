// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

namespace hum {

class LaunchGrid {
public:
    enum class Cell { Empty, Loaded, Playing, Coming, Leaving };
    enum class Fit { Unknown, Smooth, Close, Far, Leading };

    struct Row {
        double bpm = 0.0;
        Fit fit = Fit::Unknown;
        bool coming = false;
        bool loading = false;
        std::string key;
    };

    virtual ~LaunchGrid() = default;
    virtual int launchRows() const = 0;
    virtual int launchColumns() const = 0;
    virtual Cell launchCell(int row, int col) const = 0;
    virtual Row launchRow(int row) const = 0;
    virtual void pressCell(int row, int col) = 0;
    virtual void pressRow(int row) = 0;
    virtual double launchGlide() const = 0;
    virtual double launchTempo() const = 0;
};

class LaunchLoops {
public:
    struct Found {
        double startSeconds = 0.0;
        double beats = 0.0;
        bool ready = false;
        double bpm = 0.0;
    };
    virtual ~LaunchLoops() = default;
    virtual Found foundLoop(int row, int col) const = 0;
};
class LaunchStops {
public:
    virtual ~LaunchStops() = default;
    virtual void stopRow(int row) = 0;
    virtual void stopColumn(int col) = 0;
};
class LaunchWithdraw {
public:
    virtual ~LaunchWithdraw() = default;
    virtual void withdrawCell(int row, int col) = 0;
};

}

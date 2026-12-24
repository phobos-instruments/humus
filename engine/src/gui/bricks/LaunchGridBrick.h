// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/bricks/PolledBrick.h"
#include "gui/editor/BrickBindings.h"
#include "gui/editor/grids/LaunchGridModel.h"
#include "gui/editor/juce/JuceFilePicker.h"
#include "gui/editor/juce/JuceMediaLibrary.h"
#include "hum/caps/Launch.h"

namespace hum {

class FreeWindow;

class LaunchGridBrick : public PolledBrick, public juce::FileDragAndDropTarget {
public:
    static constexpr int kWidth = 576, kHeight = 300;
    static constexpr int kStrip = 20, kGap = 3, kRowButton = 120, kStopRow = 16, kRowStop = 22;
    static constexpr int kTwoLineRow = 26;

    LaunchGridBrick(BrickHost& host, std::string organism, const Bindings& bound);
    ~LaunchGridBrick() override;
    void openLoop(int row, int col);
    FreeWindow* loopWindow() const { return loopWindow_.get(); }

    void reloadValues() override { repaint(); }
    int preferredContentWidth() const override { return kWidth; }
    int preferredContentHeight(int) const override { return kHeight; }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragMove(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

    struct Hit {
        int row = -1, col = -1;
        bool rowButton = false;
        bool stop = false;
        bool rowStop = false;
        bool valid() const { return row >= 0 || stop; }
        bool slot() const { return row >= 0 && !stop && !rowButton && !rowStop; }
        bool operator==(const Hit& o) const {
            return row == o.row && col == o.col && rowButton == o.rowButton && stop == o.stop && rowStop == o.rowStop;
        }
    };
    Hit hitAt(juce::Point<int> p) const;
    juce::Rectangle<float> cellBounds(int row, int col) const;
    juce::Rectangle<float> rowBounds(int row) const;
    juce::Rectangle<float> rowStopBounds(int row) const;
    juce::Rectangle<float> stopBounds(int col) const;
    launch::LaunchGridModel& model() { return model_; }

private:
    void poll() override;
    void paintStrip(juce::Graphics& g, const LaunchGrid* grid);
    void paintCell(juce::Graphics& g, int row, int col, LaunchGrid::Cell state);
    void paintEmptyCell(juce::Graphics& g, int row, int col);
    void paintRow(juce::Graphics& g, int row, const LaunchGrid::Row& info);
    void paintRowWords(juce::Graphics& g, juce::Rectangle<float> b, int row, const LaunchGrid::Row& info,
                       juce::Colour ink);
    void paintStops(juce::Graphics& g, const LaunchGrid* grid);
    void paintRowStop(juce::Graphics& g, int row, const LaunchGrid* grid);
    void paintCarried(juce::Graphics& g);
    void pickUp(const Hit& hit, juce::Point<int> at, LaunchGrid& grid);
    Hit landingAt(juce::Point<int> p) const;
    void cellMenu(const Hit& hit, juce::Point<int> at);
    void addTempoItems(juce::PopupMenu& m, int row);
    void askTempo(int row);
    void choose(const Hit& hit);
    juce::Rectangle<float> gridArea() const;
    float rowHeight() const;
    static std::vector<std::string> pathsOf(const juce::StringArray& files);

    JuceMediaLibrary media_;
    launch::LaunchGridModel model_;
    JuceFilePicker picker_;
    std::unique_ptr<FreeWindow> loopWindow_;
    struct Carry {
        Hit from;
        juce::Point<int> grab, at;
        bool pressed = false, moving = false;
    };
    Hit hover_;
    Hit pointer_;
    Carry carry_;
    bool blink_ = false;
    int blinkTicks_ = 0;
};

}

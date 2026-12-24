// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/project/BuildScript.h"
#include "io/PatchDocument.h"

namespace hum {

class EngineHost;
class PatcherCanvas;
class PropertiesPane;

class BuildDemo : private juce::Timer {
public:
    enum class TrackKind { Audio, Midi, Video };

    struct Hooks {
        std::function<std::optional<juce::Point<int>>()> addTrackButton;
        std::function<void()> openTrackMenu;
        std::function<std::string(TrackKind)> makeTrack;
        std::function<void()> finish;
        std::function<void(juce::Point<int>)> pointTo;
        std::function<bool(const std::string&, juce::Point<int>)> pick;
    };

    BuildDemo(EngineHost& host, PatcherCanvas& canvas, PropertiesPane& props, Hooks hooks);
    ~BuildDemo() override;

    bool plan(const std::string& patchPath, std::string& error);
    double plannedSeconds(double speed) const;
    void run(double speed);
    void stop();
    bool running() const { return isTimerRunning(); }

    static constexpr int kMaxKnobsShown = 4;
    static constexpr int kMaxLevelsShown = 12;

private:
    using Where = std::function<std::optional<juce::Point<int>>()>;

    struct Beat {
        double ms = 0.0;
        std::function<void()> begin;
        std::function<void(float)> tick;
        std::function<bool()> until;
    };

    struct Turn {
        std::string organism;
        std::string param;
        double from = 0.0;
        double to = 0.0;
        bool smooth = true;
    };

    void timerCallback() override;

    void queue(double ms, std::function<void()> begin = {}, std::function<void(float)> tick = {});
    void queueUntil(std::function<bool()> done, double nominalMs);
    void queueMove(Where where, double ms);
    void queueBox(const buildscript::Step& step);
    void queueDrag(std::function<std::string()> live, const std::string& name, juce::Point<int> at);
    void queueTrack(const OrganismModel& target, TrackKind kind, juce::Point<int> at);
    void queuePick(const OrganismModel& target, juce::Point<int> at);
    void queueReclass(const OrganismModel& target);
    void queueSizes(const std::string& pickerClass, const std::string& savedClass);
    void queueParams(const OrganismModel& target, bool outboard);
    void queueTurn(const Turn& turn);
    void queueCord(const buildscript::Cord& cord);
    void queueLevels();
    void queueFinish();

    void settleNewBox(const OrganismModel& target, juce::Point<int> at);
    std::string freshBox() const;
    void pointTo(juce::Point<int> p) const;
    static juce::Point<int> pointer();
    void connect(const buildscript::Cord& cord);

    EngineHost& host_;
    PatcherCanvas& canvas_;
    PropertiesPane& props_;
    Hooks hooks_;

    PatchDocumentModel target_;
    std::map<std::string, juce::Point<int>> positions_;
    std::vector<buildscript::Cord> cords_;
    std::vector<std::string> before_;
    std::set<std::string> claimed_;
    std::vector<Turn> levels_;
    std::string made_;
    double speed_ = 1.0;

    std::deque<Beat> beats_;
    Beat current_;
    bool inBeat_ = false;
    double beatStart_ = 0.0;
};

}

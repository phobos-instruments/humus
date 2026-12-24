// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <vector>
#include <string>
#include <utility>

#include "gui/host/DawMacroTarget.h"
#include "gui/host/HostEnvironment.h"
#include "core/params/RangeEnd.h"
#include "gui/host/AutomationEdits.h"
#include "gui/host/ClipEdits.h"
#include "gui/host/DeckEdits.h"
#include "gui/host/FileEdits.h"
#include "gui/host/CueEdits.h"
#include "gui/host/MidiEdits.h"
#include "gui/host/ModEdits.h"
#include "gui/host/OscEdits.h"
#include "gui/host/ModelHost.h"
#include "gui/host/PatternEdits.h"
#include "hum/caps/Midi.h"

namespace hum::integrations {
class CommandCalls;
class IntegrationRuntime;
class ServiceCalls;
}

namespace hum {

class BrickHost : public virtual ModelHost {
public:
    ~BrickHost() override = default;

    virtual double liveParamMax(const std::string& organism, const std::string& param) = 0;
    virtual void setParamRange(const std::string& organism, const std::string& param,
                               double min, double max) = 0;
    virtual void setRollLocked(const std::string& organism, const std::string& param, bool locked) = 0;
    virtual RangeMode rangeMode(const std::string& organism, const std::string& param) const = 0;
    virtual void setRangeMode(const std::string& organism, const std::string& param, RangeMode mode) = 0;
    virtual void pushUndo() = 0;
    virtual void pushParamStep() = 0;
    virtual void beginTransaction() = 0;
    virtual void endTransaction() = 0;
    virtual void beginUndoGroup() = 0;
    virtual void endUndoGroup() = 0;
    virtual void notePanelEdit(const std::string& organism) = 0;
    virtual void retargetParams(const std::string& organism,
                                const std::function<std::string(const std::string&)>& renamed) = 0;
    virtual bool bypassed(const std::string& name) const = 0;

    virtual const std::string& documentPath() const = 0;
    virtual std::string documentFolder() const = 0;

    virtual bool isPlaying() const = 0;
    virtual double positionBeats() = 0;
    virtual void setPositionBeats(double beat) = 0;
    virtual void play() = 0;
    virtual double tempo() const = 0;
    virtual double groove() const = 0;
    virtual std::string grooveUnit() const = 0;

    virtual bool ensureAudio() = 0;
    virtual bool audioAlive() const = 0;
    virtual void injectLiveMidi(const MidiEvent& e) = 0;
    virtual void injectLiveMidiToNode(const std::string& node, const MidiEvent& e) = 0;
    virtual std::string exportAudioTake(const std::string& node, int take, const std::string& folder = {}) = 0;
    virtual void showVisuals(const std::string& organism, int width = 0, int height = 0) = 0;
    virtual bool canShowParameterControl() const = 0;
    virtual void showParameterControl(const std::string& organism, const std::string& param) = 0;
    virtual void noteNodeRolled(const std::string& organism) = 0;

    virtual const HostEnvironment& environment() const {
        static const HostEnvironment standalone;
        return standalone;
    }
    virtual std::string videoScope() const { return {}; }
    virtual integrations::ServiceCalls* serviceCalls() { return nullptr; }
    virtual integrations::CommandCalls* commandCalls() { return nullptr; }
    virtual integrations::IntegrationRuntime* integrationRuntime() { return nullptr; }
    virtual bool openSoundMaker(const std::string&, const std::string&) { return false; }
    virtual CueEdits* cues() { return nullptr; }
    std::string videoKey(const std::string& node) const { return videoScope() + node; }
    virtual int dawControlCount() const { return 0; }
    virtual std::vector<DawMacroTarget> dawControlTargets(int) const { return {}; }
    virtual int dawControlFor(const std::string&, const std::string&) const { return -1; }
    virtual void addDawControlTarget(int, const std::string&, const std::string&) {}
    virtual void removeDawControlTarget(const std::string&, const std::string&) {}
    virtual void setDawControlRange(const std::string&, const std::string&, double, double) {}

    virtual void holdPatternSync() = 0;
    virtual void releasePatternSync() = 0;

    virtual PatternEdits& patterns() = 0;
    virtual ClipEdits& clips() = 0;
    virtual DeckEdits& decks() = 0;
    virtual FileEdits& files() = 0;
    virtual MidiEdits& midi() = 0;
    virtual OscEdits& osc() = 0;
    virtual ModEdits& mod() = 0;
    virtual AutomationEdits& automation() = 0;

    void aimLearning(std::string organism, std::string param) {
        learnOrganism_ = std::move(organism);
        learnParam_ = std::move(param);
        ++learnGeneration_;
    }
    void stopAiming(const std::string& organism, const std::string& param) {
        if (organism != learnOrganism_ || param != learnParam_) return;
        learnOrganism_.clear();
        learnParam_.clear();
        ++learnGeneration_;
    }
    unsigned learnGeneration() const { return learnGeneration_; }
    bool isLearnTarget(const std::string& organism, const std::string& param) const override {
        if (learnParam_.empty() || organism != learnOrganism_) return false;
        return param == learnParam_ || param == rangeBaseOf(learnParam_);
    }

private:
    std::string learnOrganism_, learnParam_;
    unsigned learnGeneration_ = 0;
};

class PatternSyncHold {
public:
    explicit PatternSyncHold(BrickHost& host) : host_(host) { host_.holdPatternSync(); }
    ~PatternSyncHold() { host_.releasePatternSync(); }
    PatternSyncHold(const PatternSyncHold&) = delete;
    PatternSyncHold& operator=(const PatternSyncHold&) = delete;

private:
    BrickHost& host_;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "gui/host/BrickHost.h"
#include "io/PatchDocument.h"

namespace hum::lists {

inline constexpr std::string_view kRunsCues = "cues";

class ItemRunner {
public:
    virtual ~ItemRunner() = default;
    virtual void fire(int item) = 0;
    virtual void learn(int item) = 0;
    virtual int next() const = 0;
    virtual int learning() const = 0;
    virtual double progress(int item) const = 0;
    virtual bool flashing(int item) const = 0;
    virtual std::string target(int item) const = 0;
};

class CueItemRunner : public ItemRunner {
public:
    CueItemRunner(BrickHost& host, std::string organism) : host_(host), organism_(std::move(organism)) {}

    void fire(int item) override { if (auto* c = host_.cues()) c->fire(organism_, item); }
    void learn(int item) override { if (auto* c = host_.cues()) c->learn(organism_, item); }
    int next() const override { const auto* c = host_.cues(); return c != nullptr ? c->nextCue(organism_) : -1; }
    int learning() const override { const auto* c = host_.cues(); return c != nullptr ? c->learning(organism_) : -1; }
    double progress(int item) const override {
        const auto* c = host_.cues();
        return c != nullptr ? c->progress(organism_, item) : -1.0;
    }
    bool flashing(int item) const override {
        const auto* c = host_.cues();
        return c != nullptr && c->flashing(organism_, item);
    }
    std::string target(int item) const override { return cueAction(item); }

private:
    BrickHost& host_;
    std::string organism_;
};

inline std::unique_ptr<ItemRunner> runnerFor(std::string_view kind, BrickHost& host, const std::string& organism) {
    if (kind == kRunsCues) return std::make_unique<CueItemRunner>(host, organism);
    return nullptr;
}

}

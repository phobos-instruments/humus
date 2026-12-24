// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/project/BuildScript.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <map>
#include <set>

namespace hum::buildscript {

namespace {

bool lowerFirst(const Box& a, const Box& b) {
    if (a.y != b.y) return a.y > b.y;
    if (a.x != b.x) return a.x < b.x;
    return a.name < b.name;
}

class Planner {
public:
    Planner(const std::vector<Box>& boxes, const std::vector<Cord>& cords) : boxes_(boxes), cords_(cords) {
        for (const auto& b : boxes_) byName_.emplace(b.name, &b);
        for (std::size_t i = 0; i < cords_.size(); ++i) {
            const auto& c = cords_[i];
            if (!known(c.src) || !known(c.dst)) continue;
            if (c.src != c.dst) downstream_[c.src].insert(c.dst);
            into_[c.dst].push_back(i);
        }
        for (auto& entry : into_)
            std::stable_sort(entry.second.begin(), entry.second.end(), [this](std::size_t a, std::size_t b) {
                return cords_[a].inlet < cords_[b].inlet;
            });
    }

    std::vector<Step> run() {
        std::set<std::string> outboard;
        for (const auto& b : boxes_)
            if (b.outboard) outboard.insert(b.name);
        if (outboard.empty())
            for (const auto& b : boxes_)
                if (downstream_[b.name].empty()) outboard.insert(b.name);
        for (std::size_t n = 0; n < outboard.size(); ++n) place(nextReady(outboard));
        for (std::size_t i = 0; i < steps_.size(); ++i) chainsInto(steps_[i].box);

        std::set<std::string> rest;
        for (const auto& b : boxes_)
            if (placed_.count(b.name) == 0) rest.insert(b.name);
        while (!rest.empty()) {
            place(nextReady(rest));
            chainsInto(steps_.back().box);
            for (auto it = rest.begin(); it != rest.end();)
                it = placed_.count(*it) != 0 ? rest.erase(it) : std::next(it);
        }
        return steps_;
    }

private:
    bool known(const std::string& n) const { return byName_.count(n) != 0; }

    std::string nextReady(const std::set<std::string>& among) {
        const Box* ready = nullptr;
        const Box* fallback = nullptr;
        for (const auto& b : boxes_) {
            if (among.count(b.name) == 0 || placed_.count(b.name) != 0) continue;
            if (fallback == nullptr || lowerFirst(b, *fallback)) fallback = &b;
            bool clear = true;
            for (const auto& d : downstream_[b.name])
                if (among.count(d) != 0 && placed_.count(d) == 0) { clear = false; break; }
            if (clear && (ready == nullptr || lowerFirst(b, *ready))) ready = &b;
        }
        return (ready != nullptr ? ready : fallback)->name;
    }

    void chainsInto(const std::string& box) {
        for (auto i : into_[box]) {
            const auto& src = cords_[i].src;
            if (placed_.count(src) != 0) continue;
            place(src);
            chainsInto(src);
        }
    }

    void place(const std::string& name) {
        placed_.insert(name);
        Step step;
        step.box = name;
        for (std::size_t i = 0; i < cords_.size(); ++i) {
            const auto& c = cords_[i];
            if (wired_.count(i) != 0 || !known(c.src) || !known(c.dst)) continue;
            if ((c.src == name || c.dst == name) && placed_.count(c.src) != 0 && placed_.count(c.dst) != 0) {
                step.cords.push_back(i);
                wired_.insert(i);
            }
        }
        steps_.push_back(std::move(step));
    }

    const std::vector<Box>& boxes_;
    const std::vector<Cord>& cords_;
    std::map<std::string, const Box*> byName_;
    std::map<std::string, std::set<std::string>> downstream_;
    std::map<std::string, std::vector<std::size_t>> into_;
    std::set<std::string> placed_;
    std::set<std::size_t> wired_;
    std::vector<Step> steps_;
};

}

std::vector<Step> buildOrder(const std::vector<Box>& boxes, const std::vector<Cord>& cords) {
    return Planner(boxes, cords).run();
}

}

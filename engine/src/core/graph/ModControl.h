// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "core/cords/CordShape.h"
#include "core/net/ControlShape.h"

namespace hum {

inline constexpr const char* kParamSource = "param:";
inline bool isParamSource(const std::string& value) {
    return value.rfind(kParamSource, 0) == 0;
}
inline std::string paramSourceName(const std::string& value) {
    return isParamSource(value) ? value.substr(std::string(kParamSource).size()) : value;
}

struct ModMapEntry {
    std::string source;
    std::string value;
    std::string organism;
    std::string param;
    double min = 0.0;
    double max = 1.0;
    ControlShape shape;
    ControlShapeState state;
    CordShape cord;
};

struct ModParamUpdate {
    std::string organism;
    std::string param;
    double value = 0.0;
};

class ModControlMap {
public:
    void set(const std::string& source, const std::string& value,
             const std::string& organism, const std::string& param, double min, double max) {
        for (auto& e : entries_)
            if (e.source == source && e.value == value && e.organism == organism
                && e.param == param) {
                e.min = min; e.max = max; return;
            }
        ModMapEntry e;
        e.source = source; e.value = value; e.organism = organism; e.param = param;
        e.min = min; e.max = max;
        entries_.push_back(std::move(e));
    }

    void setShape(const std::string& source, const std::string& value,
                  const std::string& organism, const std::string& param,
                  const ControlShape& shape) {
        for (auto& e : entries_)
            if (e.source == source && e.value == value && e.organism == organism
                && e.param == param) {
                e.shape = shape;
                e.state = ControlShapeState{};
                return;
            }
    }
    const ControlShape* shapeOf(const std::string& source, const std::string& value,
                                const std::string& organism, const std::string& param) const {
        for (auto& e : entries_)
            if (e.source == source && e.value == value && e.organism == organism
                && e.param == param)
                return &e.shape;
        return nullptr;
    }

    void clear(const std::string& source, const std::string& value,
               const std::string& organism, const std::string& param) {
        erase([&](const ModMapEntry& e) {
            return e.source == source && e.value == value && e.organism == organism
                && e.param == param;
        });
    }
    void clearOrganism(const std::string& organism) {
        erase([&](const ModMapEntry& e) {
            return e.organism == organism || e.source == organism;
        });
    }
    void renameOrganism(const std::string& oldName, const std::string& newName) {
        for (auto& e : entries_) {
            if (e.organism == oldName) e.organism = newName;
            if (e.source == oldName) e.source = newName;
        }
    }
    template <typename Renamed>
    void retarget(const std::string& organism, const Renamed& renamed) {
        for (auto& e : entries_) if (e.organism == organism) e.param = renamed(e.param);
        erase([](const ModMapEntry& e) { return e.param.empty(); });
    }
    void clearAll() { entries_.clear(); }

    bool empty() const { return entries_.empty(); }
    const std::vector<ModMapEntry>& entries() const { return entries_; }

    void dressLast(const CordShape& cord) {
        if (!entries_.empty()) entries_.back().cord = cord;
    }
    template <typename Change>
    void changeCords(const Change& change) {
        for (auto& e : entries_) change(static_cast<const ModMapEntry&>(e), e.cord);
    }

    std::vector<ModParamUpdate>
    tick(const std::function<bool(const std::string& source, const std::string& value,
                                  float& out)>& read,
         double dt, const std::function<bool(const ModMapEntry&)>& handledElsewhere = {}) {
        std::vector<ModParamUpdate> out;
        for (auto& e : entries_) {
            if (handledElsewhere && handledElsewhere(e)) continue;
            float v = 0.0f;
            if (!read(e.source, e.value, v)) continue;
            const double shaped = advanceControlShape(e.shape, e.state, v, dt);
            if (shaped >= 0.0)
                out.push_back({e.organism, e.param, shapedToRange(e.shape, e.min, e.max, shaped)});
        }
        return out;
    }

private:
    template <typename Pred>
    void erase(Pred p) {
        std::vector<ModMapEntry> kept;
        for (auto& e : entries_) if (!p(e)) kept.push_back(e);
        entries_.swap(kept);
    }
    std::vector<ModMapEntry> entries_;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <juce_core/juce_core.h>

namespace hum {

class SceneErrorStore {
public:
    enum class Part { Shader, Script };
    struct Fresh {
        std::string key;
        juce::String scene, error;
        Part part = Part::Shader;
    };

    static SceneErrorStore& instance() {
        static SceneErrorStore s;
        return s;
    }

    void report(const std::string& key, const juce::String& scene, const juce::String& error,
                Part part = Part::Shader) {
        const juce::ScopedLock sl(lock_);
        auto& known = known_[slotOf(key, part)];
        if (known.scene == scene && known.error == error) return;
        const bool wasBroken = known.error.isNotEmpty();
        known = {key, scene, error, part};
        if (error.isNotEmpty() || wasBroken) fresh_.push_back(known);
    }

    juce::String errorFor(const std::string& key, Part part = Part::Shader) const {
        const juce::ScopedLock sl(lock_);
        const auto it = known_.find(slotOf(key, part));
        return it == known_.end() ? juce::String() : it->second.error;
    }

    std::vector<Fresh> takeFresh(const std::string& scope) {
        const juce::ScopedLock sl(lock_);
        std::vector<Fresh> mine, others;
        for (auto& f : fresh_) (f.key.rfind(scope, 0) == 0 ? mine : others).push_back(std::move(f));
        fresh_ = std::move(others);
        for (auto& f : mine) f.key = f.key.substr(scope.size());
        return mine;
    }

    static juce::String headline(const juce::String& log) {
        for (auto line : juce::StringArray::fromLines(log)) {
            line = line.trim();
            if (line.isEmpty()) continue;
            if (line.startsWithIgnoreCase("ERROR:"))
                line = line.fromFirstOccurrenceOf(":", false, false).trim();
            while (line.isNotEmpty() && line.containsChar(':')
                   && line.upToFirstOccurrenceOf(":", false, false).trim().containsOnly("0123456789"))
                line = line.fromFirstOccurrenceOf(":", false, false).trim();
            return line;
        }
        return {};
    }

private:
    static std::string slotOf(const std::string& key, Part part) {
        return part == Part::Script ? key + "\n" + "script" : key;
    }
    juce::CriticalSection lock_;
    std::map<std::string, Fresh> known_;
    std::vector<Fresh> fresh_;
};

}

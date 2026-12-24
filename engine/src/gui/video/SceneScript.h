// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

namespace juce {
class JavascriptEngine;
}

namespace hum {

class SceneScript {
public:
    using Values = std::array<float, 4>;
    struct Value {
        Values v{};
        int comps = 1;
    };
    struct Range {
        float lo = 0.0f, hi = 1.0f;
    };
    struct Frame {
        std::map<std::string, Value> uniforms;
        std::map<std::string, Value> controls;
    };

    static constexpr double kLongestCallSeconds = 0.25;

    SceneScript(const juce::String& code, const std::map<std::string, Range>& ranges,
                const std::map<std::string, Value>& startingInputs);
    ~SceneScript();

    bool running() const { return error_.isEmpty(); }
    const juce::String& error() const { return error_; }
    Frame frame(const std::map<std::string, Value>& inputs, float dt);

    static juce::String inputsJson(const std::map<std::string, Value>& inputs);

private:
    void fail(const juce::Result& r);
    std::unique_ptr<juce::JavascriptEngine> js_;
    juce::String error_;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include "core/api/HumusApi.h"
#include "gui/api/ToolInput.h"

namespace hum {

using namespace toolinput;

namespace {

constexpr const char* kBatch = "batch";
constexpr const char* kUndo = "undo";
constexpr const char* kEdit = "edit";

juce::String callRefusal(int index, const juce::String& why) {
    return "error: call " + juce::String(index + 1) + " " + why + "; nothing in the batch ran";
}

juce::String eligibility(const juce::String& name) {
    const auto* b = ToolRunner::binding(name);
    if (b == nullptr) return "names no tool";
    const auto* op = api::humusApi().find(name.toStdString());
    if (name == kBatch || name == kUndo || op == nullptr || op->permission != kEdit || b->now == nullptr)
        return "is " + name + ", which cannot go in a batch: only edits that answer at once can";
    return {};
}

}

juce::String ToolRunner::batchTool(const juce::var& in) {
    const auto* calls = in["calls"].getArray();
    if (calls == nullptr || calls->isEmpty()) return wrong("calls", "must be a list of at least one call");
    if (calls->size() > kBatchMost)
        return wrong("calls", "holds " + juce::String(calls->size()) + " calls; send at most " + juce::String(kBatchMost)
                                  + " in one batch");
    for (int i = 0; i < calls->size(); ++i) {
        const auto& c = calls->getReference(i);
        if (!c.isObject()) return callRefusal(i, "is not an object with a name and an input");
        if (const auto why = eligibility(c["name"].toString()); why.isNotEmpty()) return callRefusal(i, why);
        if (!c["input"].isVoid() && !c["input"].isObject()) return callRefusal(i, "has an input that is not an object");
    }
    juce::Array<juce::var> answers;
    juce::var refused;
    host_.beginTransaction();
    for (int i = 0; i < calls->size(); ++i) {
        const auto& c = calls->getReference(i);
        ToolCall inner;
        inner.name = c["name"].toString();
        inner.input = c["input"].isObject() ? c["input"] : juce::var(new juce::DynamicObject());
        const auto answer = binding(inner.name)->now(*this, inner);
        answers.add(object({{"name", inner.name}, {"answer", answer}}));
        if (answer.startsWith("error")) {
            refused = i + 1;
            break;
        }
    }
    host_.endTransaction();
    auto out = object({{"ran", answers.size()}, {"answers", answers}});
    if (!refused.isVoid()) out.getDynamicObject()->setProperty("refused", refused);
    return jsonText(out);
}

}

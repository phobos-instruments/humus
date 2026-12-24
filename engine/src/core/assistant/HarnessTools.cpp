// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/HarnessTools.h"

#include <utility>

namespace hum::harness {

namespace {

using V = json::Value;

V text(const char* s) { return V::fromString(s); }

V property(const char* type, const char* about) { return V::fromMembers({{"type", text(type)}, {"description", text(about)}}); }

V reasonProperty() {
    auto p = property("string",
                      "not_in_humus: nothing in Humus does this. needs_integration: it needs a kind of result (a picture, a "
                      "generated sound, a video, a download) that nothing switched on makes. needs_target: it is too open to act "
                      "on safely, so a question comes first.");
    p.set("enum", V::fromItems({text("not_in_humus"), text("needs_integration"), text("needs_target")}));
    return p;
}

}

V cannotDoTool() {
    auto properties = V::fromMembers({
        {"asked", property("string", "What the person asked for, in a few words")},
        {"reason", reasonProperty()},
        {"nearest", property("string", "The nearest thing Humus can do instead; for needs_target, the one question to ask the person")},
    });
    auto schema = V::fromMembers({{"type", text("object")},
                                  {"properties", std::move(properties)},
                                  {"required", V::fromItems({text("asked"), text("reason")})}});
    return V::fromMembers({{"name", text(kCannotDo)},
                           {"description", text("Tell the person this cannot be done here, instead of doing something else or "
                                                "pretending. Call it alone, with no other tool in the same reply.")},
                           {"input_schema", std::move(schema)}});
}

std::optional<CannotDo> cannotDoOf(const json::Value& input) {
    if (!input.isObject()) return std::nullopt;
    CannotDo c;
    c.asked = input["asked"].text();
    c.nearest = input["nearest"].text();
    const auto reason = input["reason"].text();
    if (reason == "needs_integration") c.reason = Reason::NeedsIntegration;
    else if (reason == "needs_target") c.reason = Reason::NeedsTarget;
    else c.reason = Reason::NotInHumus;
    return c;
}

std::string lookFirstNote(const std::vector<std::string>& boxes) {
    std::string listed;
    for (const auto& b : boxes) listed += (listed.empty() ? "" : "; ") + b;
    return "Not told to the person yet. Before saying Humus cannot do it, look at these boxes, whose names or descriptions "
           "match the request: " + listed + ". If one does it, or is already in the patch, do it with that box now. If none "
           "does, call cannot_do again.";
}

bool isHarnessTool(const std::string& name) { return name == kCannotDo || name == kLoad; }

}

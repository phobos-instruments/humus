// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/editor/Faceplate.h"

#include <algorithm>
#include <string>
#include <vector>

#include "gui/editor/ControlModel.h"

namespace hum {

void Faceplate::followSpan(Control& c) {
    if (!c.value || !span::follows(c.span)) return;
    const double choice = control::paramValue(host_, name_, c.span.param);
    const double wide = span::spanFor(c.span, choice), step = span::stepFor(c.span, choice);
    if (wide == c.shownSpan && step == c.shownStep) return;
    c.shownSpan = wide;
    c.shownStep = step;
    c.value->showSpan(-wide, wide, step);
    c.value->showValue(control::paramValue(host_, name_, c.param));
    syncValueLabel(c);
}

void Faceplate::pickChoice(const std::string& param, double value) {
    const double was = control::paramValue(host_, name_, param);
    host_.beginParamDrag(name_, param);
    host_.editParam(name_, param, value);
    scaleFollowers(param, was, value);
    host_.endParamDrag();
}

void Faceplate::scaleFollowers(const std::string& choice, double was, double now) {
    std::vector<std::string> scaled;
    for (const auto& c : controls_) {
        if (c.span.param != choice || !c.span.scales || c.param.empty()) continue;
        if (std::find(scaled.begin(), scaled.end(), c.param) != scaled.end()) continue;
        const double from = span::spanFor(c.span, was), to = span::spanFor(c.span, now);
        if (from <= 0.0 || to == from) continue;
        const double value = control::paramValue(host_, name_, c.param);
        host_.editParam(name_, c.param, span::scaledValue(value, from, to, span::stepFor(c.span, now)));
        scaled.push_back(c.param);
    }
}

}

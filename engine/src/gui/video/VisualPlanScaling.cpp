// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/video/VisualPlanBuilder.h"

#include <cstddef>
#include <vector>

#include "core/video/PictureFit.h"

namespace hum {

void VisualPlanBuilder::scaleSources(visual::Plan& p, const std::vector<Want>& wants) {
    std::vector<bool> placed(p.steps.size(), false);
    for (std::size_t i = 0; i < wants.size() && i < p.taps.size(); ++i) {
        if (!wants[i].isOutput) continue;
        const int scaling = (int) picturefit::modeOf(paramOr(wants[i].node, "Scaling", 0.0f));
        const float aspect = wants[i].w > 0 && wants[i].h > 0 ? (float) wants[i].w / (float) wants[i].h : 0.0f;
        std::vector<int> upstream{p.taps[i].step};
        while (!upstream.empty()) {
            const int at = upstream.back();
            upstream.pop_back();
            if (at < 0 || at >= (int) p.steps.size() || placed[(std::size_t) at]) continue;
            placed[(std::size_t) at] = true;
            auto& s = p.steps[(std::size_t) at];
            s.scaling = scaling;
            s.screenAspect = aspect;
            upstream.push_back(s.mixA);
            upstream.push_back(s.mixB);
            for (const auto& l : s.layers) upstream.push_back(l.src);
        }
    }
}

}

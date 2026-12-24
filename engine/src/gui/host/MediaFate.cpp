// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/MediaFate.h"

#include "core/app/AppPaths.h"
#include "core/project/ShareRules.h"

namespace hum::share {

namespace {

bool insideShippedAssets(const juce::File& f) {
    if (const auto shipped = bundledAssetsDir(); shipped != juce::File() && f.isAChildOf(shipped)) return true;
    for (const auto& packs : bundleCandidates(binaryDirs(), "packs"))
        if (f.isAChildOf(packs)) return true;
    if (const auto repo = sourceTreePacks(); repo != juce::File())
        return f.isAChildOf(repo) || f.isAChildOf(repo.getParentDirectory().getChildFile("assets"));
    return false;
}

}

Fate fateOf(const media::Ref& ref) {
    if (ref.text.rfind(kAssetScheme, 0) == 0) return Fate::Ships;
    if (!ref.exists) return Fate::Missing;
    if (insideShippedAssets(ref.resolved)) return Fate::Ships;
    if (!ref.resolved.existsAsFile() || !project::travels(pathOf(ref.resolved))) return Fate::LeftOut;
    return Fate::Carry;
}

void pointAt(PatchDocumentModel& model, const media::Ref& ref, const std::string& text) {
    for (auto& cm : model.organisms) {
        if (cm.name != ref.organism) continue;
        if (ref.isClip()) {
            if (ref.channel < (int) cm.pattern.channels.size())
                cm.pattern.channels[(size_t) ref.channel].audioFile = text;
        } else {
            for (auto& p : cm.properties)
                if (p.name == ref.param) p.text = text;
        }
        return;
    }
}

}

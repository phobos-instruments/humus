// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatcherCanvas.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "core/annotations/Annotations.h"
#include "core/graph/PodModel.h"
#include "gui/common/Localisation.h"
#include "gui/video/VideoSourceKinds.h"

namespace hum {

namespace {
constexpr int kPictureBackground = 9700000;
constexpr int kFirstBackgroundSource = 9700001;
}

std::vector<std::string> PatcherCanvas::videoSources() {
    std::vector<std::string> out;
    for (const auto& cm : host_.model().organisms)
        if (!pods::isVideoPortClass(cm.classRaw) && makesPicture(host_.liveOrganism(cm.name))) out.push_back(cm.name);
    std::sort(out.begin(), out.end());
    if (out.size() > (std::size_t) kMostVideoSources) out.resize((std::size_t) kMostVideoSources);
    return out;
}

juce::PopupMenu PatcherCanvas::sourceMenu(const std::string& current, int base) {
    juce::PopupMenu menu;
    menuSources_ = videoSources();
    for (int i = 0; i < (int) menuSources_.size(); ++i)
        menu.addItem(base + i, juce::String(menuSources_[(std::size_t) i]), true, menuSources_[(std::size_t) i] == current);
    return menu;
}

void PatcherCanvas::addBackgroundSubmenu(juce::PopupMenu& menu) {
    juce::PopupMenu sub;
    sub.addItem(kPictureBackground, tr("canvas-pictures.background-picture", "Picture..."));
    const auto sources = sourceMenu({}, kFirstBackgroundSource);
    sub.addSubMenu(tr("canvas-pictures.background-video", "Video"), sources);
    menu.addSubMenu(tr("canvas-pictures.background", "Background"), sub);
}

bool PatcherCanvas::runBackgroundItem(int result, juce::Point<int> at) {
    if (result == kPictureBackground) {
        choosePicture(at, true);
        return true;
    }
    return showVideoFrom(result - kFirstBackgroundSource);
}

bool PatcherCanvas::showVideoFrom(int index) {
    if (index < 0 || index >= (int) menuSources_.size()) return false;
    const auto source = menuSources_[(std::size_t) index];
    auto& edits = host_.annotations();
    const auto* current = annotation::find(host_.model().annotations, backdropInScope());
    if (current != nullptr && current->isVideo()) {
        auto a = *current;
        a.source = source;
        edits.edit(a);
    } else {
        AnnotationModel a;
        a.kind = AnnotationKind::Video;
        a.pod = scope_;
        a.source = source;
        edits.add(a);
    }
    refresh();
    return true;
}

}

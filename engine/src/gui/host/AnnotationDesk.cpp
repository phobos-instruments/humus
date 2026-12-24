// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/AnnotationDesk.h"

#include <algorithm>

#include "gui/host/BrickHost.h"
#include "core/graph/PodModel.h"
#include "gui/host/HostCore.h"
#include "io/PatchDocument.h"

namespace hum {

annotation::List& AnnotationDesk::list() { return doc_.document().annotations; }

std::string AnnotationDesk::add(AnnotationModel a) {
    annotation::normalise(a);
    if (a.id.empty() || annotation::find(list(), a.id) != nullptr) a.id = annotation::nextId(list(), a.kind);
    host_.pushUndo();
    list().push_back(a);
    annotation::fillAlone(list(), a.id);
    return a.id;
}

bool AnnotationDesk::edit(const AnnotationModel& a) {
    auto* current = annotation::find(list(), a.id);
    if (current == nullptr) return false;
    auto next = a;
    next.kind = current->kind;
    annotation::normalise(next);
    if (next == *current) return true;
    host_.pushUndo();
    const auto id = next.id;
    *annotation::find(list(), id) = std::move(next);
    annotation::fillAlone(list(), id);
    return true;
}

int AnnotationDesk::remove(const std::vector<std::string>& ids) {
    auto doomed = [&](const AnnotationModel& a) { return std::find(ids.begin(), ids.end(), a.id) != ids.end(); };
    const auto count = (int) std::count_if(list().begin(), list().end(), doomed);
    if (count == 0) return 0;
    host_.pushUndo();
    list().erase(std::remove_if(list().begin(), list().end(), doomed), list().end());
    return count;
}

bool AnnotationDesk::restack(const std::string& id, bool front) {
    const auto* a = annotation::find(list(), id);
    if (a == nullptr) return false;
    const auto& edge = front ? list().back() : list().front();
    if (edge.id == id && a->front == front) return true;
    host_.pushUndo();
    return annotation::restack(list(), id, front);
}

bool AnnotationDesk::place(const std::string& id, int x, int y, int w, int h) {
    auto* a = annotation::find(list(), id);
    if (a == nullptr) return false;
    a->x = x;
    a->y = y;
    a->w = w;
    a->h = h;
    annotation::normalise(*a);
    doc_.markDirty();
    return true;
}

void AnnotationDesk::tidy() {
    const auto& model = doc_.document();
    annotation::rehomeOrphans(list(), [&](const std::string& pod) { return pods::isPod(model, pod); });
    annotation::dropVideosWithout(list(), [&](const std::string& node) { return model.byName(node) != nullptr; });
}

}

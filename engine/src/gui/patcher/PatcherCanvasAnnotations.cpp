// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatcherCanvas.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <set>

#include "core/annotations/Annotations.h"
#include "gui/common/Dialogs.h"
#include "gui/common/Localisation.h"
#include "gui/common/NoteText.h"
#include "gui/patcher/PictureImport.h"

namespace hum {

std::string PatcherCanvas::gripAt(juce::Point<int> p) {
    const auto list = annotationsInScope();
    for (const bool front : {true, false})
        for (auto it = list.rbegin(); it != list.rend(); ++it) {
            const auto& a = **it;
            if (a.front == front && !a.clickThrough() && a.id != editingNote_ && annotationPainter_.cornerAt(a, zoom(), p))
                return a.id;
        }
    return {};
}

void PatcherCanvas::hoverAnnotation(juce::Point<int> p, bool overBox) {
    auto id = gripAt(p);
    if (id.empty()) id = hitAnnotation(p, false);
    if (overBox && !frontAnnotation(id)) id.clear();
    if (id == hoverAnnotation_) return;
    hoverAnnotation_ = id;
    refresh();
}

void PatcherCanvas::mouseExit(const juce::MouseEvent&) {
    if (hoverAnnotation_.empty()) return;
    hoverAnnotation_.clear();
    refresh();
}

bool PatcherCanvas::pressFrontAnnotation(const juce::MouseEvent& e, juce::Point<int> p) {
    const auto grip = gripAt(p);
    if (!frontAnnotation(grip.empty() ? hitAnnotation(p, false) : grip)) return false;
    return pressAnnotation(e, p);
}

bool PatcherCanvas::pressAnnotation(const juce::MouseEvent& e, juce::Point<int> p) {
    dragStart_ = p;
    if (const auto grip = gripAt(p); !grip.empty()) {
        if (noteSelection_.size() != 1 || noteSelection_.count(grip) == 0 || !selection_.empty()) {
            noteSelection_ = {grip};
            selection_.clear();
            primary_.clear();
            selectedCords_.clear();
            notifySelection();
        }
        if (const auto* a = annotation::find(host_.model().annotations, grip)) {
            resizeFrom_ = annotationBounds(*a);
            resizeCorner_ = annotationPainter_.cornerAt(*a, zoom(), p).value_or(AnnotationPainter::Corner::BottomRight);
        }
        captureNotes(grip);
        drag_ = Drag::Resize;
        refresh();
        return true;
    }
    const auto id = hitAnnotation(p, false);
    const auto* a = annotation::find(host_.model().annotations, id);
    if (a == nullptr) return false;
    const bool additive = e.mods.isShiftDown() || e.mods.isCommandDown();
    if (additive) {
        if (noteSelection_.erase(id) == 0) noteSelection_.insert(id);
    } else if (noteSelection_.count(id) == 0) {
        noteSelection_ = {id};
        selection_.clear();
        primary_.clear();
        selectedCords_.clear();
        notifySelection();
    }
    if (e.getNumberOfClicks() >= 2 && a->isNote() && !additive) {
        openNoteEditor(id);
        return true;
    }
    if (noteSelection_.count(id) == 0) {
        refresh();
        return true;
    }
    captureNotes(id);
    drag_ = Drag::Move;
    dragLead_.clear();
    origPos_.clear();
    for (auto& s : selection_) origPos_[s] = host_.position(s);
    refresh();
    return true;
}

void PatcherCanvas::captureNotes(const std::string& lead) {
    noteLead_ = lead;
    moveUndoPushed_ = false;
    noteOrig_.clear();
    for (const auto& id : noteSelection_)
        if (const auto* a = annotation::find(host_.model().annotations, id); a != nullptr && !a->clickThrough())
            noteOrig_[id] = {a->x, a->y, a->w, a->h};
}

std::optional<juce::Point<int>> PatcherCanvas::moveLead() const {
    if (const auto it = origPos_.find(dragLead_); it != origPos_.end()) return it->second;
    if (const auto it = noteOrig_.find(noteLead_); it != noteOrig_.end()) return it->second.getTopLeft();
    return std::nullopt;
}

void PatcherCanvas::pushMoveUndoOnce(juce::Point<int> moved) {
    if ((noteOrig_.empty() && origPos_.empty()) || moveUndoPushed_ || moved == juce::Point<int>()) return;
    host_.pushUndo();
    host_.markDirty();
    moveUndoPushed_ = true;
}

void PatcherCanvas::moveNotes(juce::Point<int> d) {
    for (const auto& [id, r] : noteOrig_)
        host_.annotations().place(id, r.getX() + d.x, r.getY() + d.y, r.getWidth(), r.getHeight());
}

juce::MouseCursor PatcherCanvas::gripCursor(const std::string& id, juce::Point<int> p) {
    const auto* a = annotation::find(host_.model().annotations, id);
    const auto corner = a != nullptr ? annotationPainter_.cornerAt(*a, zoom(), p) : std::nullopt;
    switch (corner.value_or(AnnotationPainter::Corner::BottomRight)) {
        case AnnotationPainter::Corner::TopLeft: return juce::MouseCursor::TopLeftCornerResizeCursor;
        case AnnotationPainter::Corner::TopRight: return juce::MouseCursor::TopRightCornerResizeCursor;
        case AnnotationPainter::Corner::BottomLeft: return juce::MouseCursor::BottomLeftCornerResizeCursor;
        case AnnotationPainter::Corner::BottomRight: break;
    }
    return juce::MouseCursor::BottomRightCornerResizeCursor;
}

void PatcherCanvas::resizeNote(juce::Point<int> p, bool freeShape) {
    const auto it = noteOrig_.find(noteLead_);
    const auto* a = annotation::find(host_.model().annotations, noteLead_);
    if (it == noteOrig_.end() || a == nullptr) return;
    const auto r = a->isNote() ? resizeFrom_ : it->second;
    const auto d = p - dragStart_;
    const bool left = resizeCorner_ == AnnotationPainter::Corner::TopLeft || resizeCorner_ == AnnotationPainter::Corner::BottomLeft;
    const bool top = resizeCorner_ == AnnotationPainter::Corner::TopLeft || resizeCorner_ == AnnotationPainter::Corner::TopRight;
    const juce::Point<int> grow(left ? -d.x : d.x, top ? -d.y : d.y);
    int w = r.getWidth() + grow.x;
    int h = r.getHeight() + grow.y;
    if (a->isPicture() && !freeShape && r.getWidth() > 0 && r.getHeight() > 0) {
        const double w0 = r.getWidth(), h0 = r.getHeight();
        const bool acrossLeads = std::abs(grow.x / w0) >= std::abs(grow.y / h0);
        const double wanted = acrossLeads ? (w0 + grow.x) / w0 : (h0 + grow.y) / h0;
        const double s = std::clamp(wanted, annotation::kPictureMinSide / std::min(w0, h0),
                                    annotation::kPictureMaxSide / std::max(w0, h0));
        w = (int) std::lround(w0 * s);
        h = (int) std::lround(h0 * s);
    }
    auto shaped = *a;
    shaped.w = w;
    shaped.h = h;
    annotation::normalise(shaped);
    const int shownH = shaped.isNote() ? notetext::boxHeight(shaped) : shaped.h;
    const int x = left ? r.getRight() - shaped.w : r.getX();
    const int y = top ? r.getBottom() - shownH : r.getY();
    pushMoveUndoOnce(d);
    host_.annotations().place(noteLead_, x, y, shaped.w, shaped.h);
}

void PatcherCanvas::selectNotesInBand() {
    noteSelection_ = bandNotes_;
    for (const auto* a : annotationsInScope())
        if (!a->clickThrough() && selectRect_.contains(annotationBounds(*a))) noteSelection_.insert(a->id);
}

std::vector<AnnotationModel> PatcherCanvas::selectedNotes() const {
    std::vector<AnnotationModel> out;
    for (const auto* a : annotationsInScope())
        if (noteSelection_.count(a->id) != 0) out.push_back(*a);
    return out;
}

void PatcherCanvas::pasteNotes(const std::vector<AnnotationModel>& notes, juce::Point<int> offset) {
    if (notes.empty()) return;
    noteSelection_.clear();
    for (auto a : notes) {
        a.id.clear();
        a.pod = scope_;
        a.x += offset.x;
        a.y += offset.y;
        noteSelection_.insert(host_.annotations().add(a));
    }
}

void PatcherCanvas::removeSelectedNotes() {
    if (noteSelection_.empty()) return;
    host_.annotations().remove({noteSelection_.begin(), noteSelection_.end()});
    noteSelection_.clear();
}

std::string PatcherCanvas::addPictureFrom(const juce::File& file, juce::Point<int> at, bool fillWindow) {
    const auto imported = pictures::importFile(file);
    if (!imported.ok()) {
        lastPictureRefusal_ = pictures::refusalText(imported.refusal);
        if (!quietRefusals_)
            dialogs::message(juce::MessageBoxIconType::WarningIcon,
                             tr("canvas-pictures.refused-title", "Picture not added"),
                             lastPictureRefusal_, this);
        return {};
    }
    AnnotationModel a;
    a.kind = AnnotationKind::Picture;
    a.pod = scope_;
    a.x = at.x;
    a.y = at.y;
    a.w = imported.width;
    a.h = imported.height;
    a.imageBase64 = imported.imageBase64;
    a.fill = fillWindow;
    const auto id = host_.annotations().add(a);
    noteSelection_.clear();
    if (!a.clickThrough()) noteSelection_.insert(id);
    selection_.clear();
    primary_.clear();
    notifySelection();
    refresh();
    return id;
}

bool PatcherCanvas::dropPictures(const juce::StringArray& files, juce::Point<int> at) {
    bool any = false;
    host_.beginTransaction();
    juce::Point<int> next = at;
    std::set<std::string> added;
    for (const auto& f : files) {
        const juce::File file(f);
        if (!pictures::looksLikePicture(file)) continue;
        any = true;
        if (const auto id = addPictureFrom(file, next); !id.empty()) {
            added.insert(id);
            next += {24, 24};
        }
    }
    host_.endTransaction();
    if (!added.empty()) noteSelection_ = added;
    refresh();
    return any;
}

}

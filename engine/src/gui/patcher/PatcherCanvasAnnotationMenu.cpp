// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatcherCanvas.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include "core/annotations/Annotations.h"
#include "gui/common/Dialogs.h"
#include "gui/common/Localisation.h"
#include "gui/patcher/AnnotationMenuIcons.h"
#include "gui/patcher/AnnotationPainter.h"
#include "gui/patcher/PictureImport.h"

namespace hum {

namespace {

enum AnnotationMenuId {
    kEditText = 1,
    kCard,
    kLock,
    kFront,
    kBack,
    kDelete,
    kReplace,
    kOriginalSize,
    kFillWindow,
    kSizeBase = 100,
    kAlignBase = 200,
    kColourBase = 300,
    kOpacityBase = 400,
    kBlurBase = 500,
    kSourceBase = 600
};

constexpr int kOpacities[] = {100, 75, 50, 25};
constexpr int kFirstUnderItem = 9600000;
constexpr int kUnderItemSpan = 1000;
constexpr std::size_t kMostUnderInMenu = 1;
constexpr int kFirstBackdropItem = kFirstUnderItem + (int) kMostUnderInMenu * kUnderItemSpan;
static_assert(kOpacityBase + (int) std::size(kOpacities) < kBlurBase, "opacity steps fit below the blur items");
static_assert(kBlurBase + (int) PictureBlur::Strong < kSourceBase, "blur levels fit below the source items");
static_assert(kSourceBase + PatcherCanvas::kMostVideoSources < kUnderItemSpan, "every source fits in a menu's span");

juce::String titleOf(const AnnotationModel& a) {
    return a.isPicture() ? tr("canvas-pictures.edit-row", "Edit Picture") : tr("canvas-notes.edit-row", "Edit Note");
}

juce::String sizeName(NoteSize s) {
    switch (s) {
        case NoteSize::Heading: return tr("canvas-notes.size-heading", "Heading");
        case NoteSize::Title: return tr("canvas-notes.size-title", "Title");
        case NoteSize::Body: break;
    }
    return tr("canvas-notes.size-body", "Body");
}

juce::String alignName(NoteAlign a) {
    switch (a) {
        case NoteAlign::Centre: return tr("canvas-notes.align-centre", "Centre");
        case NoteAlign::Right: return tr("canvas-notes.align-right", "Right");
        case NoteAlign::Left: break;
    }
    return tr("canvas-notes.align-left", "Left");
}

juce::String colourName(const std::string& role) {
    if (role == "accent") return tr("canvas-notes.colour-accent", "Accent");
    if (role == "muted") return tr("canvas-notes.colour-muted", "Muted");
    if (role == "time") return tr("canvas-notes.colour-time", "Time");
    if (role == "motion") return tr("canvas-notes.colour-motion", "Motion");
    if (role == "sense") return tr("canvas-notes.colour-sense", "Sense");
    return tr("canvas-notes.colour-plain", "Plain");
}

void addNoteItems(juce::PopupMenu& menu, const AnnotationModel& a) {
    menu.addItem(kEditText, tr("canvas-notes.edit-text", "Edit Text"));
    juce::PopupMenu sizes, aligns, colours;
    for (const auto s : {NoteSize::Body, NoteSize::Heading, NoteSize::Title})
        sizes.addItem(kSizeBase + (int) s, sizeName(s), true, a.size == s);
    for (const auto al : {NoteAlign::Left, NoteAlign::Centre, NoteAlign::Right})
        aligns.addItem(kAlignBase + (int) al, alignName(al), true, a.align == al);
    const auto current = annotation::colourRole(a.colour);
    for (int i = 0; i < (int) annotation::kColourRoles.size(); ++i) {
        const std::string role = annotation::kColourRoles[(size_t) i];
        colours.addItem(kColourBase + i, colourName(role), true, current == role,
                        menuicons::swatch(AnnotationPainter::roleColour(role), current == role));
    }
    menu.addSubMenu(tr("canvas-notes.size", "Size"), sizes);
    menu.addSubMenu(tr("canvas-notes.colour", "Colour"), colours);
    menu.addSubMenu(tr("canvas-notes.align", "Align"), aligns);
    menu.addItem(kCard, tr("canvas-notes.transparent", "Transparent"), true, !a.card);
}

juce::String blurName(PictureBlur b) {
    switch (b) {
        case PictureBlur::Soft: return tr("canvas-pictures.blur-soft", "Soft");
        case PictureBlur::Medium: return tr("canvas-pictures.blur-medium", "Medium");
        case PictureBlur::Strong: return tr("canvas-pictures.blur-strong", "Strong");
        case PictureBlur::None: break;
    }
    return tr("canvas-pictures.blur-off", "Off");
}

void addLookItems(juce::PopupMenu& menu, const AnnotationModel& a) {
    juce::PopupMenu opacity, blur;
    for (int i = 0; i < (int) std::size(kOpacities); ++i)
        opacity.addItem(kOpacityBase + i, juce::String(kOpacities[i]) + "%", true,
                        (int) std::lround(a.opacity * 100.0) == kOpacities[i]);
    for (const auto b : {PictureBlur::None, PictureBlur::Soft, PictureBlur::Medium, PictureBlur::Strong})
        blur.addItem(kBlurBase + (int) b, blurName(b), true, a.blur == b);
    menu.addSubMenu(tr("canvas-pictures.opacity", "Opacity"), opacity);
    menu.addSubMenu(tr("canvas-pictures.blur", "Blur"), blur);
}

void addPictureItems(juce::PopupMenu& menu, const AnnotationModel& a) {
    menu.addItem(kReplace, tr("canvas-pictures.replace", "Replace Picture..."));
    addLookItems(menu, a);
    menu.addItem(kOriginalSize, tr("canvas-pictures.original-size", "Original Size"), !a.fill);
}

}

juce::PopupMenu PatcherCanvas::annotationMenu(const std::string& id) {
    juce::PopupMenu menu;
    const auto* a = annotation::find(host_.model().annotations, id);
    if (a == nullptr) return menu;
    if (a->isVideo()) {
        menu.addSubMenu(tr("canvas-pictures.source", "Source"), sourceMenu(a->source, kSourceBase));
        addLookItems(menu, *a);
        menu.addSeparator();
        menu.addItem(kDelete, tr("canvas-notes.delete", "Delete"));
        return menu;
    }
    if (a->isNote()) addNoteItems(menu, *a);
    else addPictureItems(menu, *a);
    menu.addSeparator();
    if (a->isPicture()) menu.addItem(kFillWindow, tr("canvas-pictures.use-as-background", "Use as Background"), true, a->fill);
    const bool placed = !a->fillsWindow();
    menu.addItem(kLock, tr("canvas-notes.lock", "Lock"), placed, a->locked);
    menu.addItem(kFront, tr("canvas-notes.bring-to-front", "Bring to Front"), placed);
    menu.addItem(kBack, tr("canvas-notes.send-to-back", "Send to Back"), placed);
    menu.addSeparator();
    menu.addItem(kDelete, tr("canvas-notes.delete", "Delete"));
    return menu;
}

void PatcherCanvas::runAnnotationMenuItem(const std::string& id, int result) {
    const auto* found = annotation::find(host_.model().annotations, id);
    if (found == nullptr || result == 0) return;
    auto a = *found;
    auto& edits = host_.annotations();
    if (result == kEditText) { openNoteEditor(id); return; }
    if (result == kReplace) { replacePictureDialog(id); return; }
    if (result >= kSourceBase && result < kSourceBase + kMostVideoSources) {
        showVideoFrom(result - kSourceBase);
        return;
    }
    if (result == kFront || result == kBack) edits.restack(id, result == kFront);
    else if (result == kDelete) {
        noteSelection_.erase(id);
        edits.remove({id});
    } else {
        if (result == kCard) a.card = !a.card;
        else if (result == kLock) a.locked = !a.locked;
        else if (result == kFillWindow) a.fill = !a.fill;
        else if (result == kOriginalSize) {
            const auto img = pictures::decodeStored(a.imageBase64);
            if (img.isValid()) {
                a.w = img.getWidth();
                a.h = img.getHeight();
            }
        } else if (result >= kBlurBase && result <= kBlurBase + (int) PictureBlur::Strong) {
            a.blur = (PictureBlur) (result - kBlurBase);
        } else if (result >= kOpacityBase && result < kOpacityBase + (int) std::size(kOpacities)) {
            a.opacity = kOpacities[result - kOpacityBase] / 100.0;
        } else if (result >= kColourBase && result < kColourBase + (int) annotation::kColourRoles.size()) {
            a.colour = annotation::kColourRoles[(size_t) (result - kColourBase)];
        } else if (result >= kAlignBase && result <= kAlignBase + (int) NoteAlign::Right) {
            a.align = (NoteAlign) (result - kAlignBase);
        } else if (result >= kSizeBase && result <= kSizeBase + (int) NoteSize::Title) {
            a.size = (NoteSize) (result - kSizeBase);
        }
        edits.edit(a);
        if (a.clickThrough()) noteSelection_.erase(id);
    }
    refresh();
}

std::vector<std::string> PatcherCanvas::annotationsUnder(juce::Point<int> p) {
    std::vector<std::string> open, locked;
    const auto list = annotationsInScope();
    for (const bool front : {true, false})
        for (auto it = list.rbegin(); it != list.rend(); ++it)
            if ((*it)->front == front && !(*it)->fillsWindow() && annotationBounds(**it).contains(p))
                ((*it)->locked ? locked : open).push_back((*it)->id);
    open.insert(open.end(), locked.begin(), locked.end());
    if (open.size() > kMostUnderInMenu) open.resize(kMostUnderInMenu);
    return open;
}

void PatcherCanvas::addThingUnderPointer(juce::PopupMenu& menu, const std::vector<std::string>& under) {
    if (under.empty()) return;
    const auto* a = annotation::find(host_.model().annotations, under.front());
    if (a == nullptr) return;
    auto sub = annotationMenu(a->id);
    for (juce::PopupMenu::MenuItemIterator it(sub, true); it.next();)
        if (auto& item = it.getItem(); item.itemID != 0) item.itemID += kFirstUnderItem;
    menu.addSubMenu(titleOf(*a), sub);
}

std::string PatcherCanvas::backdropInScope() const {
    const auto list = annotationsInScope();
    for (auto it = list.rbegin(); it != list.rend(); ++it)
        if ((*it)->fillsWindow()) return (*it)->id;
    return {};
}

void PatcherCanvas::addBackdropSubmenu(juce::PopupMenu& menu, const std::string& id) {
    if (id.empty()) return;
    auto sub = annotationMenu(id);
    for (juce::PopupMenu::MenuItemIterator it(sub, true); it.next();)
        if (auto& item = it.getItem(); item.itemID != 0) item.itemID += kFirstBackdropItem;
    menu.addSubMenu(tr("canvas-pictures.edit-background", "Edit Background"), sub);
}

bool PatcherCanvas::runBackdropItem(const std::string& id, int result) {
    const int offset = result - kFirstBackdropItem;
    if (id.empty() || offset <= 0 || offset >= kUnderItemSpan) return false;
    runAnnotationMenuItem(id, offset);
    return true;
}

int PatcherCanvas::backdropItemForTest(const juce::String& text) {
    const auto id = backdropInScope();
    if (id.empty()) return 0;
    const auto menu = annotationMenu(id);
    for (juce::PopupMenu::MenuItemIterator it(menu, true); it.next();)
        if (it.getItem().text == text && it.getItem().itemID != 0) return it.getItem().itemID + kFirstBackdropItem;
    return 0;
}

bool PatcherCanvas::runAnnotationSubmenuItem(const std::vector<std::string>& under, int result) {
    const int offset = result - kFirstUnderItem;
    if (offset < 0 || offset >= (int) under.size() * kUnderItemSpan) return false;
    runAnnotationMenuItem(under[(std::size_t) (offset / kUnderItemSpan)], offset % kUnderItemSpan);
    return true;
}

int PatcherCanvas::annotationItemForTest(const std::vector<std::string>& under, const std::string& id,
                                         const juce::String& text) {
    const auto at = std::find(under.begin(), under.end(), id);
    if (at == under.end()) return 0;
    const auto menu = annotationMenu(id);
    for (juce::PopupMenu::MenuItemIterator it(menu, true); it.next();)
        if (it.getItem().text == text && it.getItem().itemID != 0)
            return it.getItem().itemID + kFirstUnderItem + (int) (at - under.begin()) * kUnderItemSpan;
    return 0;
}

void PatcherCanvas::choosePicture(juce::Point<int> at, bool fillWindow) {
    if (pictureFileForTest_ != juce::File()) {
        addPictureFrom(pictureFileForTest_, at, fillWindow);
        return;
    }
    chooser_ = std::make_unique<juce::FileChooser>(tr("canvas-pictures.choose", "Choose a picture"), juce::File(),
                                                   "*.png;*.jpg;*.jpeg;*.gif");
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe = juce::Component::SafePointer<PatcherCanvas>(this), at, fillWindow](const juce::FileChooser& fc) {
                              if (safe != nullptr && fc.getResult() != juce::File())
                                  safe->addPictureFrom(fc.getResult(), at, fillWindow);
                          });
}

void PatcherCanvas::replacePictureDialog(const std::string& id) {
    chooser_ = std::make_unique<juce::FileChooser>(tr("canvas-pictures.choose", "Choose a picture"), juce::File(),
                                                   "*.png;*.jpg;*.jpeg;*.gif");
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe = juce::Component::SafePointer<PatcherCanvas>(this), id](const juce::FileChooser& fc) {
                              if (safe != nullptr && fc.getResult() != juce::File())
                                  safe->replacePictureFrom(id, fc.getResult());
                          });
}

bool PatcherCanvas::replacePictureFrom(const std::string& id, const juce::File& file) {
    const auto* found = annotation::find(host_.model().annotations, id);
    if (found == nullptr || !found->isPicture()) return false;
    const auto imported = pictures::importFile(file);
    if (!imported.ok()) {
        lastPictureRefusal_ = pictures::refusalText(imported.refusal);
        if (!quietRefusals_)
            dialogs::message(juce::MessageBoxIconType::WarningIcon,
                             tr("canvas-pictures.replace", "Replace Picture..."),
                             lastPictureRefusal_, this);
        return false;
    }
    auto a = *found;
    a.imageBase64 = imported.imageBase64;
    a.h = (int) std::lround((double) a.w * imported.height / std::max(1, imported.width));
    host_.annotations().edit(a);
    refresh();
    return true;
}

}

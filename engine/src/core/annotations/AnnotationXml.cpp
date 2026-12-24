// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/annotations/AnnotationXml.h"

#include <cstddef>
#include <set>
#include <string>

#include "core/annotations/Annotations.h"
#include "core/annotations/PictureDecode.h"
#include "core/xml/Base64.h"
#include "core/xml/Xml.h"

namespace hum::annotation {

namespace {

constexpr const char* kSection = "annotations";
constexpr const char* kNoteTag = "note";
constexpr const char* kPictureTag = "picture";
constexpr const char* kVideoTag = "video";
constexpr const char* kImageTag = "image";
constexpr const char* kEarlierImageTag = "png";
constexpr const char* kFrontLayer = "front";
constexpr const char* kFillWindow = "window";

const char* sizeName(NoteSize s) {
    switch (s) {
        case NoteSize::Heading: return "heading";
        case NoteSize::Title: return "title";
        case NoteSize::Body: break;
    }
    return "body";
}

NoteSize sizeFrom(const std::string& s) {
    if (s == "heading") return NoteSize::Heading;
    if (s == "title") return NoteSize::Title;
    return NoteSize::Body;
}

const char* alignName(NoteAlign a) {
    switch (a) {
        case NoteAlign::Centre: return "centre";
        case NoteAlign::Right: return "right";
        case NoteAlign::Left: break;
    }
    return "left";
}

NoteAlign alignFrom(const std::string& s) {
    if (s == "centre") return NoteAlign::Centre;
    if (s == "right") return NoteAlign::Right;
    return NoteAlign::Left;
}

const char* blurName(PictureBlur b) {
    switch (b) {
        case PictureBlur::Soft: return "soft";
        case PictureBlur::Medium: return "medium";
        case PictureBlur::Strong: return "strong";
        case PictureBlur::None: break;
    }
    return "none";
}

PictureBlur blurFrom(const std::string& s) {
    if (s == "soft") return PictureBlur::Soft;
    if (s == "medium") return PictureBlur::Medium;
    if (s == "strong") return PictureBlur::Strong;
    return PictureBlur::None;
}

AnnotationKind kindOf(const xml::Element& e) {
    if (e.hasTag(kPictureTag)) return AnnotationKind::Picture;
    if (e.hasTag(kVideoTag)) return AnnotationKind::Video;
    return AnnotationKind::Note;
}

const char* tagOf(AnnotationKind kind) {
    switch (kind) {
        case AnnotationKind::Picture: return kPictureTag;
        case AnnotationKind::Video: return kVideoTag;
        case AnnotationKind::Note: break;
    }
    return kNoteTag;
}

std::string storedImage(const xml::Element& e) {
    const auto* data = e.child(kImageTag);
    if (data == nullptr) data = e.child(kEarlierImageTag);
    if (data == nullptr) return {};
    auto text = data->allSubText();
    if (base64::decodedSizeAtMost(text) > picture::kStoredLimits.maxBytes) return {};
    return text;
}

AnnotationModel readOne(const xml::Element& e) {
    AnnotationModel a;
    a.kind = kindOf(e);
    a.id = e.attribute("id");
    a.pod = e.attribute("pod");
    a.x = e.intAttribute("x", 0);
    a.y = e.intAttribute("y", 0);
    a.w = e.intAttribute("w", 0);
    a.h = e.intAttribute("h", 0);
    a.colour = e.attribute("colour", kPlain);
    a.locked = e.boolAttribute("locked", false);
    a.front = e.attribute("layer") == kFrontLayer;
    if (a.isNote()) {
        a.size = sizeFrom(e.attribute("size"));
        a.align = alignFrom(e.attribute("align"));
        a.card = e.boolAttribute("card", false);
        a.text = e.allSubText();
    } else {
        a.opacity = e.doubleAttribute("opacity", 1.0);
        a.blur = blurFrom(e.attribute("blur"));
        a.fill = e.attribute("fill") == kFillWindow;
        if (a.isVideo()) a.source = e.attribute("source");
        else a.imageBase64 = storedImage(e);
    }
    normalise(a);
    return a;
}

void writeOne(xml::Element& section, const AnnotationModel& a) {
    auto* e = section.addChild(tagOf(a.kind));
    e->setAttribute("id", a.id);
    if (!a.pod.empty()) e->setAttribute("pod", a.pod);
    if (a.isVideo()) {
        e->setAttribute("source", a.source);
        if (a.opacity < 1.0) e->setAttribute("opacity", a.opacity);
        if (a.blur != PictureBlur::None) e->setAttribute("blur", blurName(a.blur));
        return;
    }
    e->setAttribute("x", a.x);
    e->setAttribute("y", a.y);
    e->setAttribute("w", a.w);
    if (colourRole(a.colour) != kPlain) e->setAttribute("colour", a.colour);
    if (a.locked) e->setAttribute("locked", 1);
    if (a.front) e->setAttribute("layer", kFrontLayer);
    if (a.isNote()) {
        if (a.size != NoteSize::Body) e->setAttribute("size", sizeName(a.size));
        if (a.align != NoteAlign::Left) e->setAttribute("align", alignName(a.align));
        if (a.card) e->setAttribute("card", 1);
        if (a.h > 0) e->setAttribute("h", a.h);
        if (!a.text.empty()) e->addText(a.text);
        return;
    }
    e->setAttribute("h", a.h);
    if (a.opacity < 1.0) e->setAttribute("opacity", a.opacity);
    if (a.blur != PictureBlur::None) e->setAttribute("blur", blurName(a.blur));
    if (a.fill) e->setAttribute("fill", kFillWindow);
    if (!a.imageBase64.empty()) e->addChild(kImageTag)->addText(a.imageBase64.str());
}

}

void read(const xml::Element& root, std::vector<AnnotationModel>& out) {
    out.clear();
    const auto* section = root.child(kSection);
    if (section == nullptr) return;
    std::set<std::string> seen;
    for (const auto* e : section->children()) {
        if (!e->hasTag(kNoteTag) && !e->hasTag(kPictureTag) && !e->hasTag(kVideoTag)) continue;
        auto a = readOne(*e);
        if (a.id.empty() || seen.count(a.id) > 0) a.id = nextId(out, a.kind);
        seen.insert(a.id);
        out.push_back(std::move(a));
    }
    oneFillPerPod(out);
}

void write(xml::Element& root, const std::vector<AnnotationModel>& list) {
    if (auto* old = root.child(kSection)) root.removeChild(old);
    if (list.empty()) return;
    auto* section = root.addChild(kSection);
    for (const auto& a : list) writeOne(*section, a);
}

}

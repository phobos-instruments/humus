// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>

#include "core/annotations/Annotations.h"
#include "core/app/AppPaths.h"
#include "core/graph/PodModel.h"
#include "gui/api/ToolInput.h"
#include "gui/common/NoteText.h"
#include "gui/patcher/PictureImport.h"
#include "gui/video/VideoSourceKinds.h"

namespace hum {

namespace {

using toolinput::number;
using toolinput::wrong;

constexpr std::array<const char*, 3> kSizes{"body", "heading", "title"};
constexpr std::array<const char*, 3> kAligns{"left", "centre", "right"};
constexpr std::array<const char*, 4> kBlurs{"none", "soft", "medium", "strong"};

template <typename Names>
int indexOf(const Names& names, const juce::String& want) {
    for (int i = 0; i < (int) names.size(); ++i)
        if (want.equalsIgnoreCase(names[(size_t) i])) return i;
    return -1;
}

juce::String listed(const char* const* names, size_t count) {
    juce::StringArray out;
    for (size_t i = 0; i < count; ++i) out.add(names[i]);
    return out.joinIntoString(", ");
}

juce::String applyStyle(const juce::var& in, AnnotationModel& a) {
    if (in.hasProperty("text")) a.text = in["text"].toString().toStdString();
    if (in.hasProperty("size")) {
        const int s = indexOf(kSizes, in["size"].toString());
        if (s < 0) return wrong("size", "must be one of " + listed(kSizes.data(), kSizes.size()));
        a.size = (NoteSize) s;
    }
    if (in.hasProperty("align")) {
        const int al = indexOf(kAligns, in["align"].toString());
        if (al < 0) return wrong("align", "must be one of " + listed(kAligns.data(), kAligns.size()));
        a.align = (NoteAlign) al;
    }
    if (in.hasProperty("colour")) {
        const int c = indexOf(annotation::kColourRoles, in["colour"].toString());
        if (c < 0) return wrong("colour", "must be one of " + listed(annotation::kColourRoles.data(), annotation::kColourRoles.size()));
        a.colour = annotation::kColourRoles[(size_t) c];
    }
    if (in.hasProperty("blur")) {
        const int b = indexOf(kBlurs, in["blur"].toString());
        if (b < 0) return wrong("blur", "must be one of " + listed(kBlurs.data(), kBlurs.size()));
        if (a.isNote()) return wrong("blur", "only a picture or a video takes a blur");
        a.blur = (PictureBlur) b;
    }
    if (in.hasProperty("card")) a.card = (bool) in["card"];
    if (in.hasProperty("locked")) a.locked = (bool) in["locked"];
    if (const auto o = number(in, "opacity")) a.opacity = *o;
    if (const auto x = number(in, "x")) a.x = (int) *x;
    if (const auto y = number(in, "y")) a.y = (int) *y;
    if (const auto w = number(in, "width")) a.w = (int) *w;
    if (const auto h = number(in, "height")) a.h = (int) *h;
    return {};
}

bool knownLayer(const juce::String& layer) {
    return layer == "front" || layer == "back";
}

juce::String applyFill(const juce::var& in, AnnotationModel& a) {
    if (!in.hasProperty("fill")) return {};
    const auto fill = in["fill"].toString();
    if (fill != "window" && fill != "none") return wrong("fill", "must be window or none");
    if (a.isVideo()) return fill == "window" ? juce::String() : wrong("fill", "a video always fills the window");
    if (fill == "window" && !a.isPicture()) return wrong("fill", "only a picture can fill the window");
    a.fill = fill == "window";
    return {};
}

juce::String applySource(AssistantHost& host, const juce::var& in, AnnotationModel& a) {
    if (!in.hasProperty("source")) return a.isVideo() ? wrong("source", "must name the box whose picture it shows") : juce::String();
    if (!a.isVideo()) return wrong("source", "only a video takes a source");
    const auto source = toolinput::text(in, "source");
    const auto* box = host.model().byName(source);
    if (box == nullptr || pods::isVideoPortClass(box->classRaw) || !makesPicture(host.liveOrganism(source)))
        return wrong("source", "names no box that makes a picture; any box with a video outlet, or a video output, can");
    a.source = source;
    return {};
}

juce::String loadPicture(const juce::var& in, AnnotationModel& a, bool keepWidth, const browser::SharedPlaces& shared) {
    juce::String error;
    const auto path = toolinput::sharedFile(in["file"].toString(), "file", shared, "a PNG, JPEG or GIF picture", error);
    if (!path) return error;
    const auto file = fileAt(*path);
    const auto imported = pictures::importFile(file);
    if (!imported.ok()) return "error: " + pictures::refusalText(imported.refusal);
    a.imageBase64 = imported.imageBase64;
    if (!keepWidth || a.w <= 0) a.w = imported.width;
    a.h = (int) std::lround((double) a.w * imported.height / std::max(1, imported.width));
    if (const auto h = number(in, "height")) a.h = (int) *h;
    return {};
}

}

juce::String ToolRunner::annotate(const juce::var& in) {
    const auto action = in["action"].toString();
    auto& edits = host_.annotations();
    if (action == "remove") {
        const auto id = toolinput::text(in, "id");
        if (edits.remove({id}) == 0) return wrong("id", "names no note, picture or video; list_patch lists them");
        edited_ = true;
        return "removed " + juce::String(id);
    }
    if (action == "edit") {
        const auto id = toolinput::text(in, "id");
        const auto* found = annotation::find(host_.model().annotations, id);
        if (found == nullptr) return wrong("id", "names no note, picture or video; list_patch lists them");
        auto a = *found;
        if (const auto err = applyStyle(in, a); err.isNotEmpty()) return err;
        if (in.hasProperty("source"))
            if (const auto err = applySource(host_, in, a); err.isNotEmpty()) return err;
        const auto layer = in["layer"].toString();
        if (in.hasProperty("layer") && !knownLayer(layer)) return wrong("layer", "must be front or back");
        if (const auto err = applyFill(in, a); err.isNotEmpty()) return err;
        if (in.hasProperty("file")) {
            if (!a.isPicture()) return wrong("file", "only a picture takes a file");
            if (const auto err = loadPicture(in, a, true, sharedPlaces()); err.isNotEmpty()) return err;
        }
        host_.beginUndoGroup();
        edits.edit(a);
        if (in.hasProperty("layer")) edits.restack(id, layer == "front");
        host_.endUndoGroup();
        edited_ = true;
        return juce::String(id) + " changed";
    }
    if (action != "add") return wrong("action", "must be add, edit or remove");
    AnnotationModel a;
    const auto kind = in["kind"].toString();
    if (kind != "note" && kind != "picture" && kind != "video") return wrong("kind", "must be note, picture or video");
    a.kind = kind == "picture" ? AnnotationKind::Picture : kind == "video" ? AnnotationKind::Video : AnnotationKind::Note;
    a.card = a.isNote();
    a.pod = toolinput::text(in, "pod");
    if (!a.pod.empty() && !pods::isPod(host_.model(), a.pod)) return wrong("pod", "names no pod; leave it out for the top canvas");
    if (const auto err = applyStyle(in, a); err.isNotEmpty()) return err;
    if (in.hasProperty("layer") && !knownLayer(in["layer"].toString())) return wrong("layer", "must be front or back");
    a.front = in["layer"].toString() == "front";
    if (const auto err = applyFill(in, a); err.isNotEmpty()) return err;
    if (const auto err = applySource(host_, in, a); err.isNotEmpty()) return err;
    if (a.isPicture()) {
        if (const auto err = loadPicture(in, a, in.hasProperty("width"), sharedPlaces()); err.isNotEmpty()) return err;
    } else if (a.isNote() && a.text.empty()) {
        return wrong("text", "must say something for a note");
    }
    const auto id = edits.add(a);
    edited_ = true;
    return juce::String(id) + " added";
}

juce::var ToolRunner::annotationsJson() const {
    juce::Array<juce::var> out;
    for (const auto& a : host_.model().annotations) {
        auto* o = new juce::DynamicObject();
        o->setProperty("id", juce::String(a.id));
        o->setProperty("kind", a.isPicture() ? "picture" : a.isVideo() ? "video" : "note");
        if (!a.pod.empty()) o->setProperty("pod", juce::String(a.pod));
        o->setProperty("x", a.x);
        o->setProperty("y", a.y);
        o->setProperty("width", a.w);
        o->setProperty("height", a.isNote() ? notetext::boxHeight(a) : a.h);
        if (a.isNote()) {
            o->setProperty("text", juce::String(a.text));
            o->setProperty("size", kSizes[(size_t) a.size]);
            o->setProperty("align", kAligns[(size_t) a.align]);
            o->setProperty("colour", juce::String(annotation::colourRole(a.colour)));
            o->setProperty("card", a.card);
        } else {
            o->setProperty("opacity", a.opacity);
            if (a.blur != PictureBlur::None) o->setProperty("blur", kBlurs[(size_t) a.blur]);
            if (a.isVideo()) o->setProperty("source", juce::String(a.source));
            if (a.fillsWindow()) o->setProperty("fill", "window");
        }
        if (a.locked) o->setProperty("locked", true);
        if (a.front) o->setProperty("layer", "front");
        out.add(juce::var(o));
    }
    return out;
}

}

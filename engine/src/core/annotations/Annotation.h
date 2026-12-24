// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <cstddef>
#include <string>

#include "io/SharedString.h"

namespace hum {

enum class AnnotationKind { Note, Picture, Video };
enum class PictureBlur { None, Soft, Medium, Strong };
enum class NoteSize { Body, Heading, Title };
enum class NoteAlign { Left, Centre, Right };

struct AnnotationModel {
    std::string id;
    std::string pod;
    AnnotationKind kind = AnnotationKind::Note;
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    std::string text;
    NoteSize size = NoteSize::Body;
    bool card = false;
    std::string colour;
    NoteAlign align = NoteAlign::Left;
    SharedString imageBase64;
    std::string source;
    PictureBlur blur = PictureBlur::None;
    double opacity = 1.0;
    bool locked = false;
    bool front = false;
    bool fill = false;

    bool isNote() const { return kind == AnnotationKind::Note; }
    bool isPicture() const { return kind == AnnotationKind::Picture; }
    bool isVideo() const { return kind == AnnotationKind::Video; }
    bool fillsWindow() const { return (isPicture() && fill) || isVideo(); }
    bool clickThrough() const { return locked || fillsWindow(); }

    bool operator==(const AnnotationModel& o) const {
        return id == o.id && pod == o.pod && kind == o.kind && x == o.x && y == o.y && w == o.w && h == o.h
               && text == o.text && size == o.size && card == o.card && colour == o.colour && align == o.align
               && imageBase64 == o.imageBase64 && source == o.source && blur == o.blur
               && opacity == o.opacity && locked == o.locked
               && front == o.front && fill == o.fill;
    }
    bool operator!=(const AnnotationModel& o) const { return !(*this == o); }
};

namespace annotation {

inline constexpr int kNoteDefaultWidth = 240;
inline constexpr int kNoteMinWidth = 40;
inline constexpr int kNoteMaxWidth = 1600;
inline constexpr int kNoteMaxHeight = 4096;
inline constexpr std::size_t kNoteMaxChars = 4000;
inline constexpr int kPictureMinSide = 16;
inline constexpr int kPictureMaxSide = 4096;
inline constexpr int kPlaceLimit = 1000000;

inline constexpr const char* kPlain = "plain";
inline constexpr std::array<const char*, 6> kColourRoles{kPlain, "accent", "muted", "time", "motion", "sense"};

}

}

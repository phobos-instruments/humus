// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/params/ValueText.h"
#include "core/video/SceneControls.h"
#include "hum/LayoutSpec.h"

namespace hum::scenepanel {

inline constexpr int kPad = 6, kHead = 14, kCellW = 54, kPitch = 58, kRowH = 78, kRows = 2, kGap = 8;
inline constexpr int kHalfH = 28, kHalfTop = 6, kHalfGap = 8, kPagerW = 22;
inline constexpr int kSectionH = kHead + kRows * kRowH + kPad;
static_assert(kHalfTop + 2 * kHalfH + kHalfGap <= kRowH);

struct Item {
    int control = -1;
    int part = 0;
};

struct Cell {
    bool half = false;
    std::vector<Item> items;
};

struct Section {
    std::string title;
    std::vector<Cell> cells;
    int x = 0, w = 0, rows = kRows;
};

struct Page {
    std::vector<Section> sections;
};

inline std::string pretty(const std::string& name) {
    std::string out = name;
    std::replace(out.begin(), out.end(), '_', ' ');
    return out;
}

inline bool shown(const scenecontrols::Control& c) { return !c.param.empty() || c.slot >= 0; }

inline bool halfHeight(scenecontrols::Kind k) {
    using scenecontrols::Kind;
    return k == Kind::Toggle || k == Kind::Button || k == Kind::Counter;
}

inline int partsOf(const scenecontrols::Control& c) { return c.param.empty() ? scenecontrols::slotsOf(c.kind) : 1; }

inline std::vector<Cell> cellsOf(const std::vector<scenecontrols::Control>& controls, const std::vector<int>& members) {
    std::vector<Cell> cells;
    for (const int i : members) {
        const auto& c = controls[(std::size_t) i];
        if (halfHeight(c.kind)) {
            if (!cells.empty() && cells.back().half && cells.back().items.size() < 2) cells.back().items.push_back({i, 0});
            else cells.push_back({true, {{i, 0}}});
            continue;
        }
        for (int p = 0; p < partsOf(c); ++p) cells.push_back({false, {{i, p}}});
    }
    return cells;
}

inline int columnsOf(int cells, int rows = kRows) { return (cells + rows - 1) / rows; }
inline int innerWidth(int columns) { return columns * kPitch - (kPitch - kCellW); }
inline int sectionWidth(int columns) { return innerWidth(columns) + 2 * kPad; }
inline int columnsFitting(int width) { return std::max(1, (width - 2 * kPad + kPitch - kCellW) / kPitch); }

inline std::vector<Section> sectionsOf(const std::vector<scenecontrols::Control>& controls,
                                       const std::string& ungrouped, int maxColumns) {
    std::vector<std::string> groups;
    for (const auto& c : controls)
        if (shown(c) && std::find(groups.begin(), groups.end(), c.group) == groups.end()) groups.push_back(c.group);
    std::vector<Section> out;
    const auto most = (std::size_t) (maxColumns * kRows);
    for (const auto& g : groups) {
        std::vector<int> members;
        for (int i = 0; i < (int) controls.size(); ++i)
            if (shown(controls[(std::size_t) i]) && controls[(std::size_t) i].group == g) members.push_back(i);
        const auto cells = cellsOf(controls, members);
        const auto title = g.empty() ? ungrouped : pretty(g);
        for (std::size_t from = 0, part = 1; from < cells.size(); from += most, ++part) {
            Section s;
            s.title = part == 1 ? title : title + " " + std::to_string(part);
            s.cells.assign(cells.begin() + (long) from, cells.begin() + (long) std::min(cells.size(), from + most));
            out.push_back(std::move(s));
        }
    }
    return out;
}

inline std::vector<Page> packed(std::vector<Section> sections, int room) {
    std::vector<Page> pages;
    int used = 0;
    for (auto& s : sections) {
        s.w = sectionWidth(columnsOf((int) s.cells.size()));
        if (pages.empty() || used + kGap + s.w > room) {
            pages.emplace_back();
            used = -kGap;
        }
        used += kGap + s.w;
        pages.back().sections.push_back(std::move(s));
    }
    for (auto& p : pages) {
        int total = 0;
        for (const auto& s : p.sections) total += s.w;
        const int n = (int) p.sections.size();
        const int extra = std::max(0, room - total - kGap * (n - 1));
        int x = 0;
        for (int k = 0; k < n; ++k) {
            auto& s = p.sections[(std::size_t) k];
            s.w += extra / n + (k < extra % n ? 1 : 0);
            s.x = x;
            x += s.w + kGap;
        }
    }
    return pages;
}

inline void lineUpLoneGroups(std::vector<Page>& pages, int room) {
    for (auto& p : pages)
        if (p.sections.size() == 1 && (int) p.sections[0].cells.size() <= columnsFitting(room)) p.sections[0].rows = 1;
}

inline std::vector<Page> pagesOf(const std::vector<scenecontrols::Control>& controls, const std::string& ungrouped,
                                 int width) {
    auto pages = packed(sectionsOf(controls, ungrouped, columnsFitting(width)), width);
    int room = width;
    if (pages.size() > 1) {
        room = width - kPagerW;
        pages = packed(sectionsOf(controls, ungrouped, columnsFitting(room)), room);
    }
    lineUpLoneGroups(pages, room);
    return pages;
}

inline LayoutSpec::Control placed(LayoutSpec::ControlType type, const std::string& param, const std::string& label,
                                  int x, int y, int w, int h) {
    LayoutSpec::Control c;
    c.type = type;
    c.param = param;
    c.label = label;
    c.x = x;
    c.y = y;
    c.w = w;
    c.h = h;
    return c;
}

inline std::string partLabel(const scenecontrols::Control& c, int part) {
    using scenecontrols::Kind;
    const auto name = pretty(c.label.empty() ? c.name : c.label);
    if (c.kind == Kind::XY) return name + (part == 0 ? " x" : " y");
    if (c.kind == Kind::Colour) return name + (part == 0 ? " r" : part == 1 ? " g" : " b");
    return name;
}

inline void placeFull(LayoutSpec& spec, const scenecontrols::Control& c, int part, int x, int y) {
    using scenecontrols::Kind;
    using CT = LayoutSpec::ControlType;
    const auto param = scenecontrols::paramsOf(c)[(std::size_t) part];
    if (c.kind == Kind::Menu) {
        spec.controls.push_back(placed(CT::Label, {}, partLabel(c, part), x, y + 8, kCellW, 14));
        auto m = placed(CT::Combo, param, {}, x, y + 26, kCellW, 22);
        m.extra["spread"] = "1";
        for (int o = 0; o < scenecontrols::menuCount(c); ++o)
            m.options.push_back(o < (int) c.labels.size() && !c.labels[(std::size_t) o].empty()
                                    ? c.labels[(std::size_t) o]
                                    : smartValueText(scenecontrols::menuValue(c, o)));
        spec.controls.push_back(std::move(m));
        return;
    }
    auto k = placed(CT::Knob, param, partLabel(c, part), x, y, kCellW, kRowH);
    if (c.param.empty() && (c.kind == Kind::Fader || c.kind == Kind::XY)) {
        k.extra["shown-range"] = smartValueText(c.lo) + "," + smartValueText(c.hi);
        if (c.whole) k.extra["shown-whole"] = "1";
    }
    spec.controls.push_back(std::move(k));
}

inline void placeHalf(LayoutSpec& spec, const scenecontrols::Control& c, int x, int y) {
    using CT = LayoutSpec::ControlType;
    const bool toggle = c.kind == scenecontrols::Kind::Toggle;
    auto b = placed(toggle ? CT::LitButton : CT::Momentary, scenecontrols::paramsOf(c)[0], partLabel(c, 0), x, y,
                    kCellW, kHalfH);
    b.extra["icon"] = "none";
    if (!toggle) b.extra["look"] = "lit";
    spec.controls.push_back(std::move(b));
}

inline LayoutSpec specFor(const std::vector<scenecontrols::Control>& controls, const Page& page, int width) {
    using CT = LayoutSpec::ControlType;
    LayoutSpec spec;
    spec.width = width;
    spec.height = kSectionH;
    for (const auto& s : page.sections) {
        auto frame = placed(CT::Label, {}, s.title, s.x, 0, s.w, kSectionH);
        frame.extra["style"] = "section";
        spec.controls.push_back(std::move(frame));
    }
    for (const auto& s : page.sections) {
        const int cols = columnsOf((int) s.cells.size(), s.rows);
        const int left = s.x + (s.w - innerWidth(cols)) / 2;
        const int top = kHead + (kRows - s.rows) * kRowH / 2;
        for (std::size_t i = 0; i < s.cells.size(); ++i) {
            const auto& cell = s.cells[i];
            const int x = left + (int) (i % (std::size_t) cols) * kPitch;
            const int y = top + (int) (i / (std::size_t) cols) * kRowH;
            if (!cell.half) {
                placeFull(spec, controls[(std::size_t) cell.items[0].control], cell.items[0].part, x, y);
            } else if (cell.items.size() == 1) {
                placeHalf(spec, controls[(std::size_t) cell.items[0].control], x, y + (kRowH - kHalfH) / 2);
            } else {
                for (std::size_t k = 0; k < cell.items.size(); ++k)
                    placeHalf(spec, controls[(std::size_t) cell.items[k].control], x,
                              y + kHalfTop + (int) k * (kHalfH + kHalfGap));
            }
        }
    }
    return spec;
}

}

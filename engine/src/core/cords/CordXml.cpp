// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/cords/CordXml.h"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <string>
#include <vector>

#include "core/xml/Xml.h"

namespace hum::cords {

namespace {

constexpr const char* kBends = "bends";
constexpr const char* kStyle = "cord-style";
constexpr const char* kOldRightAngles = "right-angles";
constexpr int kFarthest = 1000000;

std::vector<int> numbersIn(const std::string& text) {
    std::vector<int> out;
    const char* at = text.data();
    const char* const end = at + text.size();
    while (at != end && out.size() < CordShape::kMostBends * 2) {
        if (*at == ' ') {
            ++at;
            continue;
        }
        int v = 0;
        const auto [next, error] = std::from_chars(at, end, v);
        if (error != std::errc{}) return {};
        out.push_back(std::clamp(v, -kFarthest, kFarthest));
        at = next;
    }
    return out;
}

}

CordShape read(const xml::Element& cord) {
    CordShape shape;
    shape.style = cord.boolAttribute(kOldRightAngles) ? CordStyle::RightAngles : cordStyleNamed(cord.attribute(kStyle));
    const auto numbers = numbersIn(cord.attribute(kBends));
    for (std::size_t i = 1; i < numbers.size(); i += 2) shape.bends.push_back({numbers[i - 1], numbers[i]});
    return shape;
}

void write(xml::Element& cord, const CordShape& shape) {
    if (shape.style != CordStyle::Loose) cord.setAttribute(kStyle, std::string(nameOf(shape.style)));
    if (shape.bends.empty()) return;
    std::string text;
    for (const auto& b : shape.bends) {
        if (!text.empty()) text += ' ';
        text += std::to_string(b.x) + ' ' + std::to_string(b.y);
    }
    cord.setAttribute(kBends, text);
}

}

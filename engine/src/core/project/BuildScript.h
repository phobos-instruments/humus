// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace hum::buildscript {

enum class CordKind { Audio, Midi, Video, Control };

struct Box {
    std::string name;
    std::string cls;
    int x = 0;
    int y = 0;
    bool outboard = false;
};

struct Cord {
    CordKind kind = CordKind::Audio;
    std::string src;
    int outlet = 0;
    std::string dst;
    int inlet = 0;
};

struct Step {
    std::string box;
    std::vector<std::size_t> cords;
};

std::vector<Step> buildOrder(const std::vector<Box>& boxes, const std::vector<Cord>& cords);

}

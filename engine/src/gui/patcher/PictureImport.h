// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include <juce_graphics/juce_graphics.h>

#include "core/annotations/PictureDecode.h"

namespace hum::pictures {

struct Imported {
    std::string imageBase64;
    int width = 0;
    int height = 0;
    picture::Refusal refusal = picture::Refusal::None;

    bool ok() const { return refusal == picture::Refusal::None && !imageBase64.empty(); }
};

bool looksLikePicture(const juce::File& file);
Imported importFile(const juce::File& file);
Imported importBytes(const void* data, size_t size);
juce::Image decodeStored(const std::string& imageBase64);
juce::String refusalText(picture::Refusal refusal);

}

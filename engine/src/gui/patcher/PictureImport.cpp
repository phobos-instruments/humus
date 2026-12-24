// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PictureImport.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "core/annotations/Annotations.h"
#include "gui/common/Localisation.h"
#include "core/xml/Base64.h"

namespace hum::pictures {

namespace {

juce::Image imageFrom(const picture::Decoded& d) {
    juce::Image img(juce::Image::ARGB, d.width, d.height, false);
    juce::Image::BitmapData out(img, juce::Image::BitmapData::writeOnly);
    const auto rowBytes = (size_t) d.width * 4;
    for (int y = 0; y < d.height; ++y)
        std::memcpy(out.getLinePointer(y), d.bgraPremultiplied.data() + rowBytes * (size_t) y, rowBytes);
    return img;
}

constexpr float kJpegQuality = 0.9f;

bool opaque(const juce::Image& img) {
    if (!img.hasAlphaChannel()) return true;
    const juce::Image::BitmapData px(img, juce::Image::BitmapData::readOnly);
    for (int y = 0; y < img.getHeight(); ++y)
        for (int x = 0; x < img.getWidth(); ++x)
            if (px.getPixelColour(x, y).getAlpha() != 0xff) return false;
    return true;
}

juce::MemoryBlock encoded(const juce::Image& img, juce::ImageFileFormat& format) {
    juce::MemoryOutputStream out;
    if (!format.writeImageToStream(img, out)) return {};
    return out.getMemoryBlock();
}

std::string storedOf(const juce::Image& img) {
    juce::PNGImageFormat png;
    auto best = encoded(img, png);
    if (opaque(img)) {
        juce::JPEGImageFormat jpeg;
        jpeg.setQuality(kJpegQuality);
        if (auto smaller = encoded(img, jpeg); smaller.getSize() > 0 && (best.isEmpty() || smaller.getSize() < best.getSize()))
            best = std::move(smaller);
    }
    if (best.isEmpty()) return {};
    return base64::encode(static_cast<const std::uint8_t*>(best.getData()), best.getSize());
}

}

bool looksLikePicture(const juce::File& file) {
    return file.hasFileExtension("png;jpg;jpeg;gif");
}

Imported importBytes(const void* data, size_t size) {
    Imported out;
    const auto decoded = picture::decode(static_cast<const std::uint8_t*>(data), size, picture::kImportLimits);
    if (!decoded.ok()) {
        out.refusal = decoded.refusal;
        return out;
    }
    auto img = imageFrom(decoded);
    const auto [w, h] = annotation::fitSize(decoded.width, decoded.height, picture::kStoredLimits.maxSide);
    if (w != decoded.width || h != decoded.height) img = img.rescaled(w, h, juce::Graphics::highResamplingQuality);
    out.imageBase64 = storedOf(img);
    out.width = w;
    out.height = h;
    if (out.imageBase64.empty() || base64::decodedSizeAtMost(out.imageBase64) > picture::kStoredLimits.maxBytes) {
        out.imageBase64.clear();
        out.refusal = picture::Refusal::TooLarge;
    }
    return out;
}

Imported importFile(const juce::File& file) {
    Imported out;
    const auto size = file.getSize();
    if (size <= 0 || (std::uint64_t) size > picture::kImportLimits.maxBytes) {
        out.refusal = size <= 0 ? picture::Refusal::NotAPicture : picture::Refusal::TooManyBytes;
        return out;
    }
    juce::MemoryBlock bytes;
    if (!file.loadFileAsData(bytes)) {
        out.refusal = picture::Refusal::Unreadable;
        return out;
    }
    return importBytes(bytes.getData(), bytes.getSize());
}

juce::Image decodeStored(const std::string& imageBase64) {
    std::vector<std::uint8_t> bytes;
    if (!base64::decode(imageBase64, bytes, picture::kStoredLimits.maxBytes)) return {};
    const auto decoded = picture::decode(bytes.data(), bytes.size(), picture::kStoredLimits);
    return decoded.ok() ? imageFrom(decoded) : juce::Image();
}

juce::String refusalText(picture::Refusal refusal) {
    switch (refusal) {
        case picture::Refusal::TooManyBytes:
            return tr("canvas-pictures.too-many-bytes", "This file is over 64 MB, too big for a picture.");
        case picture::Refusal::NotAPicture:
            return tr("canvas-pictures.not-a-picture", "This file isn't a PNG, JPEG or GIF picture.");
        case picture::Refusal::TooLarge:
            return tr("canvas-pictures.too-large", "This picture has too many pixels. Make it smaller and try again.");
        case picture::Refusal::Unreadable:
            return tr("canvas-pictures.unreadable", "This picture can't be read. Save it as PNG and try again.");
        case picture::Refusal::None: break;
    }
    return {};
}

}

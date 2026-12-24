// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/annotations/PictureDecode.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include "wuffs-v0.4.c"

namespace hum::picture {

namespace {

const char kTooManyPixels[] = "humus: too many pixels";

constexpr std::uint8_t kPngMagic[] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
constexpr std::uint8_t kJpegMagic[] = {0xff, 0xd8, 0xff};

bool startsWith(const std::uint8_t* data, std::size_t size, const void* magic, std::size_t n) {
    return size >= n && std::memcmp(data, magic, n) == 0;
}

class Callbacks : public wuffs_aux::DecodeImageCallbacks {
public:
    explicit Callbacks(const Limits& limits) : limits_(limits) {}

    AllocPixbufResult AllocPixbuf(const wuffs_base__image_config& config, bool uninitialised) override {
        const auto w = (std::uint64_t) config.pixcfg.width();
        const auto h = (std::uint64_t) config.pixcfg.height();
        if (w == 0 || h == 0 || w * h > limits_.maxPixels) return AllocPixbufResult(kTooManyPixels);
        return DecodeImageCallbacks::AllocPixbuf(config, uninitialised);
    }

private:
    Limits limits_;
};

Refusal refusalFor(const std::string& message) {
    if (message == wuffs_aux::DecodeImage_UnsupportedImageFormat) return Refusal::NotAPicture;
    if (message == wuffs_aux::DecodeImage_MaxInclDimensionExceeded || message == kTooManyPixels)
        return Refusal::TooLarge;
    return Refusal::Unreadable;
}

}

Format sniff(const std::uint8_t* data, std::size_t size) {
    if (data == nullptr) return Format::Unknown;
    if (startsWith(data, size, kPngMagic, sizeof kPngMagic)) return Format::Png;
    if (startsWith(data, size, "GIF87a", 6) || startsWith(data, size, "GIF89a", 6)) return Format::Gif;
    if (startsWith(data, size, kJpegMagic, sizeof kJpegMagic)) return Format::Jpeg;
    return Format::Unknown;
}

Decoded decode(const std::uint8_t* data, std::size_t size, const Limits& limits) {
    Decoded out;
    if (size > limits.maxBytes) {
        out.refusal = Refusal::TooManyBytes;
        return out;
    }
    out.format = sniff(data, size);
    if (out.format == Format::Unknown) {
        out.refusal = Refusal::NotAPicture;
        return out;
    }
    Callbacks callbacks(limits);
    wuffs_aux::sync_io::MemoryInput input(data, size);
    auto result = wuffs_aux::DecodeImage(
        callbacks, input, wuffs_aux::DecodeImageArgQuirks::DefaultValue(),
        wuffs_aux::DecodeImageArgFlags::DefaultValue(), wuffs_aux::DecodeImageArgPixelBlend::DefaultValue(),
        wuffs_aux::DecodeImageArgBackgroundColor::DefaultValue(),
        wuffs_aux::DecodeImageArgMaxInclDimension((uint32_t) limits.maxSide));
    if (!result.error_message.empty() || !result.pixbuf.pixcfg.is_valid()) {
        out.refusal = refusalFor(result.error_message);
        return out;
    }
    const auto plane = result.pixbuf.plane(0);
    out.width = (int) result.pixbuf.pixcfg.width();
    out.height = (int) result.pixbuf.pixcfg.height();
    const auto rowBytes = (std::size_t) out.width * 4;
    if (plane.ptr == nullptr || plane.width < rowBytes || plane.height < (std::size_t) out.height) {
        out = Decoded{};
        out.refusal = Refusal::Unreadable;
        return out;
    }
    out.bgraPremultiplied.resize(rowBytes * (std::size_t) out.height);
    for (int row = 0; row < out.height; ++row)
        std::memcpy(out.bgraPremultiplied.data() + rowBytes * (std::size_t) row,
                    plane.ptr + plane.stride * (std::size_t) row, rowBytes);
    return out;
}

}

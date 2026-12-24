// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <optional>
#include <string>

#include "core/cords/CordShape.h"

namespace hum {

enum class CordKind { Audio, Midi, Video, Control };

struct CordId {
    CordKind kind = CordKind::Audio;
    std::string src;
    int srcOutlet = 0;
    std::string dst;
    int dstInlet = 0;
};

class CordShapeEdits {
public:
    using Change = std::function<void(const std::string& src, const std::string& dst, CordShape& shape)>;

    virtual ~CordShapeEdits() = default;

    virtual CordShape cordShape(const CordId& cord) = 0;
    virtual void setCordShape(const CordId& cord, const CordShape& shape) = 0;
    virtual void changeCordShapes(const Change& change) = 0;
    virtual std::optional<CordStyle> dressNewCords(std::optional<CordStyle> style) = 0;
};

class NewCordsLike {
public:
    NewCordsLike(CordShapeEdits& host, CordStyle style) : host_(host), before_(host.dressNewCords(style)) {}
    ~NewCordsLike() { host_.dressNewCords(before_); }
    NewCordsLike(const NewCordsLike&) = delete;
    NewCordsLike& operator=(const NewCordsLike&) = delete;

private:
    CordShapeEdits& host_;
    std::optional<CordStyle> before_;
};

}

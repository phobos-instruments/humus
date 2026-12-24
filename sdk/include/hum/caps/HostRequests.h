// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

namespace hum {

class StartsTransport {
public:
    virtual ~StartsTransport() = default;
    virtual unsigned playRequests() const = 0;
};

class EchoesParams {
public:
    struct Echo {
        const char* param = nullptr;
        double value = 0.0;
    };
    virtual ~EchoesParams() = default;
    virtual int takeEchoes(Echo* out, int capacity) = 0;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>

#include "core/integrations/Ask.h"
#include "core/integrations/Services.h"

namespace hum::integrations {

struct FileTarget {
    std::string organism;
    std::string param;
};

struct MadeSound {
    Answer answer;
    bool loaded = false;
};

using OnMadeSound = std::function<void(const MadeSound&)>;

class ServiceCalls {
public:
    virtual ~ServiceCalls() = default;
    virtual bool canGet(Want want) const = 0;
    virtual bool get(const std::string& link, Want want, const FileTarget& target) = 0;
    virtual bool canMakeSound() const = 0;
    virtual bool makeSound(const std::string& words, const FileTarget& target) { return makeSound(words, target, -1.0, {}); }
    virtual bool makeSound(const std::string& words, const FileTarget& target, double seconds, OnMadeSound made) = 0;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

namespace hum {

class PatchSaver {
public:
    virtual ~PatchSaver() = default;
    virtual std::string openPatchFile() const = 0;
    virtual bool saveOpenPatch(std::string& error) = 0;
    virtual bool savePatchAt(const std::string& chosen, std::string& landed, std::string& error) = 0;
};

}

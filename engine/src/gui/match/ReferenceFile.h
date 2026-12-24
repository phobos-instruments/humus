// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <functional>
#include <memory>
#include <string>

#include "core/match/StereoAudio.h"

namespace hum::match {

inline constexpr double kLongestReferenceSeconds = 600.0;

std::shared_ptr<const StereoAudio> readReference(const std::string& path, const std::function<bool()>& abandon);

}

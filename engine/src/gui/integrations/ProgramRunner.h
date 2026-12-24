// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "core/integrations/Provider.h"

namespace hum::integrations {

inline constexpr std::size_t kMostOutputBytes = 8u << 20;
inline constexpr std::size_t kLongestOutputLine = 8192;
inline constexpr int kStopWatchMs = 50;
inline constexpr int kExitWaitMs = 2000;

ProgramRun runChildProgram(const std::vector<std::string>& argv, double timeoutSeconds,
                           const std::function<bool()>& stopped, const Context::LineSink& onLine);

}

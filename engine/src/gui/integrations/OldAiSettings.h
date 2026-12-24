// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

namespace hum::integrations {

inline constexpr const char* kOldAiCarried = "ai.carried-to-integrations";

void carryOverOldAiSettings();
void answerWithoutCarryingOver();

}

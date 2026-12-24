// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_core/juce_core.h>

#include "core/integrations/Ask.h"

namespace hum::integrations {

juce::String answerProblem(Service service, const Answer& answer);

}

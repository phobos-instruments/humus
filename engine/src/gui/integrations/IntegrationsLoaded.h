// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>

namespace hum::integrations::loaded {

using Listener = std::function<void()>;

int listen(Listener listener);
void forget(int token);
void announce();

}

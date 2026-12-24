// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationsLoaded.h"

#include <map>
#include <mutex>
#include <utility>
#include <vector>

namespace hum::integrations::loaded {

namespace {

struct Listeners {
    std::mutex lock;
    std::map<int, Listener> byToken;
    int last = 0;
};

Listeners& listeners() {
    static Listeners all;
    return all;
}

}

int listen(Listener listener) {
    auto& l = listeners();
    const std::lock_guard<std::mutex> g(l.lock);
    l.byToken[++l.last] = std::move(listener);
    return l.last;
}

void forget(int token) {
    auto& l = listeners();
    const std::lock_guard<std::mutex> g(l.lock);
    l.byToken.erase(token);
}

void announce() {
    std::vector<Listener> now;
    {
        auto& l = listeners();
        const std::lock_guard<std::mutex> g(l.lock);
        for (const auto& [token, listener] : l.byToken) now.push_back(listener);
    }
    for (const auto& listener : now)
        if (listener) listener();
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/EngineHost.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <string>

#include "hum/caps/HostRequests.h"

namespace hum {

namespace {
constexpr double kTempoNudge = 0.005;
constexpr int kEchoesPerTick = 16;
}

void EngineHost::serviceOrganismAsks() {
    if (graph_ == nullptr) return;
    bool askedToPlay = false;
    double leadTempo = 0.0;
    for (const auto& c : model_.organisms) {
        auto* o = liveOrganism(c.name);
        if (o == nullptr) continue;
        if (auto* s = dynamic_cast<StartsTransport*>(o)) askedToPlay = notePlayAsk(c.name, o, s->playRequests()) || askedToPlay;
        if (auto* e = dynamic_cast<EchoesParams*>(o)) takeEchoesFrom(c.name, *e);
        if (leadTempo <= 0.0) leadTempo = o->masterTempo();
    }
    if (askedToPlay && !playing_) play();
    followLeadTempo(leadTempo);
}

bool EngineHost::notePlayAsk(const std::string& organism, const void* who, unsigned count) {
    auto [it, fresh] = playAsks_.try_emplace(organism, PlayAsk{who, count});
    const bool asked = !fresh && it->second.who == who && it->second.count != count;
    it->second = {who, count};
    return asked;
}

void EngineHost::takeEchoesFrom(const std::string& organism, EchoesParams& source) {
    std::array<EchoesParams::Echo, kEchoesPerTick> echoes{};
    const int n = source.takeEchoes(echoes.data(), (int) echoes.size());
    if (n <= 0) return;
    LiveControlScope live(*this);
    for (int i = 0; i < n; ++i)
        if (const auto& e = echoes[(std::size_t) i]; e.param != nullptr) setParam(organism, e.param, e.value);
}

void EngineHost::followLeadTempo(double bpm) {
    if (bpm <= 0.0 || !link_ || !linkEnabled_.load(std::memory_order_relaxed)) return;
    if (std::abs(bpm - linkLedTempo_) < kTempoNudge) return;
    linkLedTempo_ = bpm;
    link_->proposeTempo(bpm);
}

}

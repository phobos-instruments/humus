// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>

namespace hum {

enum class TransportControl { GoToStart, PlayFromStart, Play, Stop, Record, Loop, Click, Undo, Redo, Panic };

inline constexpr std::array<TransportControl, 10> kTransportControls{
    TransportControl::GoToStart, TransportControl::PlayFromStart, TransportControl::Play,
    TransportControl::Stop,      TransportControl::Record,        TransportControl::Loop,
    TransportControl::Click,     TransportControl::Undo,          TransportControl::Redo,
    TransportControl::Panic};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Setlist/Setlist.h"

#include <cstddef>

namespace hum {

using namespace setlist;

namespace {

constexpr double kRefreshSeconds = 4.0;

Hue hueOf(setlist::Fit fit) {
    switch (fit) {
        case setlist::Fit::Smooth: return Hue::Green;
        case setlist::Fit::Close: return Hue::Yellow;
        case setlist::Fit::Far: return Hue::Red;
        case setlist::Fit::Unknown: return Hue::Grey;
    }
    return Hue::Grey;
}

LaunchGrid::Fit gridFit(setlist::Fit fit) {
    switch (fit) {
        case setlist::Fit::Smooth: return LaunchGrid::Fit::Smooth;
        case setlist::Fit::Close: return LaunchGrid::Fit::Close;
        case setlist::Fit::Far: return LaunchGrid::Fit::Far;
        case setlist::Fit::Unknown: return LaunchGrid::Fit::Unknown;
    }
    return LaunchGrid::Fit::Unknown;
}

}

void Setlist::lightPads() {
    auto& want = lamps_.want;
    want.fill(Lamp{});
    const auto& lead = leadSong_ != kNoSong ? songs_[(std::size_t) leadSong_] : nullptr;
    const SongFacts leadFacts = lead != nullptr ? lead->facts(songBpm(leadSong_)) : SongFacts{};
    bool stopping = false;
    for (int r = 0; r < size_.songs; ++r) {
        const auto& song = songs_[(std::size_t) r];
        const bool onPads = r < kPadRows;
        for (int c = 0; c < size_.columns; ++c) {
            const auto& col = cols_[(std::size_t) c];
            Lamp lamp;
            auto cell = Cell::Empty;
            if (song != nullptr && song->loaded(c)) {
                const bool playing = col.now().song == r && col.now().target > 0.0f;
                const bool leaving = playing && (col.queuedStop || (due_.song != kNoSong && due_.song != r));
                const bool coming = !playing && (due_.song == r || col.queued == r);
                stopping = stopping || col.queuedStop;
                if (leaving) lamp = {Hue::Red, false, true};
                else if (playing) lamp = {Hue::Green, false, false};
                else if (coming) lamp = {Hue::Green, false, true};
                else lamp = {Hue::Grey, true, false};
                cell = leaving ? Cell::Leaving : playing ? Cell::Playing : coming ? Cell::Coming : Cell::Loaded;
            }
            if (onPads && c < kPadCols) want[(std::size_t) lampIndex({PadKind::Cell, r, c})] = lamp;
            showCell_[(std::size_t) (r * kMaxStems + c)].store(cell, std::memory_order_relaxed);
        }
        Lamp side;
        auto fit = Fit::Unknown;
        if (song != nullptr && song->any()) {
            if (due_.song == r) side = {Hue::White, false, true};
            else if (r == leadSong_ && songSounding(r)) side = {Hue::White, false, false};
            else if (lead == nullptr) side = {Hue::Grey, true, false};
            else side = {hueOf(fitBetween(leadFacts, song->facts(songBpm(r)))), false, false};
            if (r == leadSong_ && songSounding(r)) fit = Fit::Leading;
            else if (lead != nullptr) fit = gridFit(fitBetween(leadFacts, song->facts(songBpm(r))));
        }
        if (onPads) want[(std::size_t) lampIndex({PadKind::Song, r, 0})] = side;
        showFit_[(std::size_t) r].store(fit, std::memory_order_relaxed);
        showComing_[(std::size_t) r].store(due_.song == r, std::memory_order_relaxed);
    }
    const int glide = glideChoice();
    for (int b = 0; b <= (int) Top::Glide16; ++b)
        want[(std::size_t) lampIndex({PadKind::Top, 0, b})] = {Hue::Orange, b != glide, false};
    want[(std::size_t) lampIndex({PadKind::Top, 0, (int) Top::Follow})] =
        {follow() == Follow::Stretch ? Hue::Blue : Hue::Purple, false, false};
    want[(std::size_t) lampIndex({PadKind::Top, 0, (int) Top::Stop})] = {Hue::Red, !stopping, stopping};
    if (sinceRefresh_ >= kRefreshSeconds) {
        sinceRefresh_ = 0.0;
        lamps_.forget();
    }
    lampCount_ = padsOn() ? lamps_.flush(padLayout(), lampOut_.data(), (int) lampOut_.size()) : 0;
}

}

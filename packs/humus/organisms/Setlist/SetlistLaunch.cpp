// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Setlist/Setlist.h"

#include <algorithm>
#include <cstddef>
#include <limits>

namespace hum {

using namespace setlist;

namespace {
constexpr double kDueSlack = 1.0e-6;
constexpr double kLaunchPulseSeconds = 0.05;
}

double Setlist::gridBeat(const Transport& t) const {
    if (startingNow_) return t.beats();
    return nextGridBeat(t.beats(), launchGridBeats((int) params.get("Launch", 1.0), t.beatsPerBar()));
}

bool Setlist::songSounding(int song) const {
    for (const auto& col : cols_)
        if (col.now().song == song && col.now().target > 0.0f) return true;
    return false;
}

bool Setlist::anyPlaying() const {
    for (const auto& col : cols_)
        if (col.now().song != kNoSong && col.now().target > 0.0f) return true;
    return due_.song != kNoSong;
}

void Setlist::launchSong(int song, const Transport& t, bool dropNow) {
    const auto& s = songs_[(std::size_t) song];
    if (s == nullptr || !s->any()) return;
    const double at = gridBeat(t);
    const double now = lead_.load(std::memory_order_relaxed) > 0.0 ? lead_.load(std::memory_order_relaxed) : t.tempo();
    const double to = songBpm(song) > 0.0 ? songBpm(song) : now;
    const int bars = anyPlaying() && leadsTempo() ? glideBarsAt(glideChoice()) : 0;
    glide_ = glideBetween(now, to, at, bars, t.beatsPerBar());
    const bool afterGlide = (Drop) (int) params.get("Drop", 0.0) == Drop::AfterGlide;
    due_ = {song, afterGlide && !dropNow ? glide_.endBeat() : at};
    leadSong_ = song;
    for (auto& col : cols_) {
        col.queued = kNoSong;
        col.queuedStop = false;
    }
}

void Setlist::launchStem(int song, int stem, const Transport& t) {
    auto& col = cols_[(std::size_t) stem];
    const double at = gridBeat(t);
    if (col.now().song == song && col.now().target > 0.0f) {
        col.queued = kNoSong;
        col.queuedStop = true;
        col.queuedAt = at;
        return;
    }
    const auto& s = songs_[(std::size_t) song];
    if (s == nullptr || !s->loaded(stem)) return;
    if (!anyPlaying()) {
        const double to = songBpm(song) > 0.0 ? songBpm(song) : t.tempo();
        glide_ = glideBetween(t.tempo(), to, at, 0, t.beatsPerBar());
        leadSong_ = song;
    }
    col.queued = song;
    col.queuedStop = false;
    col.queuedAt = at;
}

void Setlist::pressStem(const Pad& pad, const Transport& t) {
    auto& col = cols_[(std::size_t) pad.col];
    lastPress_ = {true, pad, queueOf(col), {}, glide_, leadSong_};
    launchStem(pad.row, pad.col, t);
    lastPress_.after = queueOf(col);
}

void Setlist::withdraw(const Pad& pad) {
    const bool same = lastPress_.valid && lastPress_.pad.kind == pad.kind && lastPress_.pad.row == pad.row &&
                      lastPress_.pad.col == pad.col;
    if (!same) return;
    lastPress_.valid = false;
    auto& col = cols_[(std::size_t) pad.col];
    if (!(queueOf(col) == lastPress_.after)) return;
    col.queued = lastPress_.before.song;
    col.queuedStop = lastPress_.before.stop;
    col.queuedAt = lastPress_.before.at;
    glide_ = lastPress_.glide;
    leadSong_ = lastPress_.leadSong;
}

void Setlist::stopAll(const Transport& t) {
    const double at = gridBeat(t);
    due_ = {};
    for (auto& col : cols_) {
        col.queued = kNoSong;
        col.queuedStop = col.now().song != kNoSong;
        col.queuedAt = at;
    }
}

void Setlist::stopSong(int song, const Transport& t) {
    const double at = gridBeat(t);
    if (due_.song == song) due_ = {};
    for (auto& col : cols_) {
        if (col.queued == song) {
            col.queued = kNoSong;
            col.queuedStop = false;
        }
        if (col.now().song != song || col.now().target <= 0.0f) continue;
        col.queuedStop = true;
        col.queuedAt = at;
    }
}

void Setlist::stopPart(int c, const Transport& t) {
    auto& col = cols_[(std::size_t) c];
    col.queued = kNoSong;
    col.queuedStop = col.now().song != kNoSong && col.now().target > 0.0f;
    if (col.queuedStop) col.queuedAt = gridBeat(t);
}

double Setlist::earliestDue() const {
    double best = std::numeric_limits<double>::infinity();
    if (due_.song != kNoSong) best = due_.at;
    for (const auto& col : cols_)
        if (col.queued != kNoSong || col.queuedStop) best = std::min(best, col.queuedAt);
    return best;
}

double Setlist::positionOf(int song, int stem) const {
    const auto& s = songs_[(std::size_t) song];
    if (s == nullptr) return 0.0;
    for (int c = 0; c < size_.columns; ++c) {
        const auto& v = cols_[(std::size_t) c].now();
        if (v.song == song && v.target > 0.0f && s->together(c, stem)) return v.pos;
    }
    return 0.0;
}

void Setlist::switchColumn(Column& col, int song, double pos, bool restart) {
    const bool same = col.now().song == song && (song == kNoSong || col.now().target > 0.0f);
    if (same && !restart) return;
    col.now().target = 0.0f;
    if (song == kNoSong) return;
    col.front = 1 - col.front;
    auto& v = col.now();
    v.song = song;
    v.pos = pos;
    v.len = 0;
    v.duck = 1.0f;
    v.gain = 0.0f;
    v.target = 1.0f;
    v.ended = false;
    v.stretch.reset();
}

void Setlist::fireDue(double beat, int) {
    if (due_.song != kNoSong && due_.at <= beat + kDueSlack) {
        const int song = due_.song;
        const auto& s = songs_[(std::size_t) song];
        for (int c = 0; c < size_.columns; ++c)
            switchColumn(cols_[(std::size_t) c], s != nullptr && s->loaded(c) ? song : kNoSong, 0.0, true);
        due_ = {};
        launchLeft_ = kLaunchPulseSeconds;
    }
    for (int c = 0; c < kMaxStems; ++c) {
        auto& col = cols_[(std::size_t) c];
        if ((col.queued == kNoSong && !col.queuedStop) || col.queuedAt > beat + kDueSlack) continue;
        if (col.queuedStop) switchColumn(col, kNoSong, 0.0, false);
        else switchColumn(col, col.queued, positionOf(col.queued, c), false);
        col.queued = kNoSong;
        col.queuedStop = false;
    }
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Setlist/Setlist.h"

#include <algorithm>
#include <cstddef>

#include "Setlist/SetlistNames.h"
#include "hum/Registry.h"

namespace hum {

using namespace setlist;

namespace {
constexpr long kFirstSeed = 0x5E7100L;
}

Setlist::Setlist(Size size) : size_(size.valid() ? size : kPickerSize) {
    for (int s = 0; s < kMaxSongs; ++s)
        for (int c = 0; c < kMaxStems; ++c)
            slotNames_[(std::size_t) (s * kMaxStems + c)] = {playParam(s, c), loopStartParam(s, c), loopBeatsParam(s, c)};
    long seed = kFirstSeed;
    for (auto& col : cols_)
        for (auto& v : col.voices) v = std::make_unique<Voice>(seed++);
}

void Setlist::prepare(double sampleRate, int) {
    sampleRate_ = sampleRate > 0.0 ? sampleRate : kDefaultSampleRate;
    for (auto& col : cols_)
        for (auto& v : col.voices) v->stretch.prepare(sampleRate_);
    reset();
}

void Setlist::reset() {
    for (auto& col : cols_) {
        for (auto& v : col.voices) {
            v->song = kNoSong;
            v->pos = 0.0;
            v->len = 0;
            v->duck = 1.0f;
            v->ended = false;
            v->gain = v->target = 0.0f;
            v->stretch.reset();
        }
        col.queued = kNoSong;
        col.queuedStop = false;
    }
    due_ = {};
    glide_ = {};
    leadSong_ = kNoSong;
    lastPress_ = {};
    primed_ = false;
    wasPlaying_ = false;
    expectBeat_ = -1.0;
    waitingCount_ = 0;
    fromMidiCount_ = 0;
    lead_.store(0.0, std::memory_order_relaxed);
    lamps_.forget();
}

void Setlist::loadFrom(const OrganismState& state) {
    Organism::loadFrom(state);
    loadFromFile({});
}

void Setlist::loadFromFile(const std::string&) {
    SetPaths paths;
    for (int s = 0; s < size_.songs; ++s)
        for (int c = 0; c < size_.columns; ++c)
            paths[(std::size_t) s][(std::size_t) c] = resolvePath(params.getText(fileParam(s, c)), "Setlist");
    loader_.want(paths);
}

int Setlist::masterPart(const Song& s, int song) const {
    const int picked = (int) params.get(kTempoClipParams[(std::size_t) song], 0.0) - 1;
    if (picked >= 0 && picked < size_.columns && s.loaded(picked)) return picked;
    return s.first();
}

double Setlist::partBpm(const Song& s, int song, int stem) const {
    if (!s.loaded(stem)) return 0.0;
    const double typed = params.get(kTempoParams[(std::size_t) song], 0.0);
    if (typed > 0.0 && s.together(stem, masterPart(s, song))) return typed;
    return s.part(stem).bpm();
}

double Setlist::songBpm(int song) const {
    if (song < 0 || song >= size_.songs) return 0.0;
    const double typed = params.get(kTempoParams[(std::size_t) song], 0.0);
    if (typed > 0.0) return typed;
    const auto& s = songs_[(std::size_t) song];
    if (s == nullptr || !s->any()) return 0.0;
    return s->part(masterPart(*s, song)).bpm();
}

int Setlist::glideChoice() const {
    return pickedGlide_ >= 0 ? pickedGlide_ : (int) params.get("Glide", 3.0);
}

Setlist::Follow Setlist::follow() const {
    return (Follow) (pickedFollow_ >= 0 ? pickedFollow_ : (int) params.get("Follow", 0.0));
}

void Setlist::echo(const char* param, double value) { echoes_.post({param, value}); }

int Setlist::takeEchoes(Echo* out, int capacity) {
    int n = 0;
    while (n < capacity && echoes_.take(out[n])) ++n;
    return n;
}

void Setlist::pickTop(int button) {
    if (button <= (int) Top::Glide16) {
        pickedGlide_ = button;
        echo("Glide", button);
        return;
    }
    if (button == (int) Top::Follow) {
        pickedFollow_ = follow() == Follow::Stretch ? (int) Follow::Turntable : (int) Follow::Stretch;
        echo("Follow", pickedFollow_);
    }
}

void Setlist::settlePicks() {
    const int glide = (int) params.get("Glide", 3.0);
    const int follow = (int) params.get("Follow", 0.0);
    if (glide != seenGlide_ || glide == pickedGlide_) pickedGlide_ = -1;
    if (follow != seenFollow_ || follow == pickedFollow_) pickedFollow_ = -1;
    seenGlide_ = glide;
    seenFollow_ = follow;
}

void Setlist::readParams(const Transport& t) {
    settlePicks();
    std::array<bool, kMaxSongs> now{};
    for (int s = 0; s < size_.songs; ++s) now[(std::size_t) s] = params.get(kSongParams[(std::size_t) s], 0.0) >= 0.5;
    std::array<bool, kMaxSongs * kMaxStems> cells{};
    for (int s = 0; s < size_.songs; ++s)
        for (int c = 0; c < size_.columns; ++c) {
            const auto at = (std::size_t) (s * kMaxStems + c);
            cells[at] = params.get(slotNames_[at].play, 0.0) >= 0.5;
        }
    std::array<bool, kMaxSongs> stopRows{};
    for (int s = 0; s < size_.songs; ++s)
        stopRows[(std::size_t) s] = params.get(kStopRowParams[(std::size_t) s], 0.0) >= 0.5;
    std::array<bool, kMaxStems> stopColumns{};
    for (int c = 0; c < size_.columns; ++c)
        stopColumns[(std::size_t) c] = params.get(kStopColumnParams[(std::size_t) c], 0.0) >= 0.5;
    const bool stop = params.get("Stop", 0.0) >= 0.5;
    if (!primed_) {
        primed_ = true;
        lastSongParam_ = now;
        lastStopRowParam_ = stopRows;
        lastStopColumnParam_ = stopColumns;
        lastPlayParam_ = cells;
        lastStopParam_ = stop;
    }
    for (int s = 0; s < size_.songs; ++s)
        for (int c = 0; c < size_.columns; ++c) {
            const auto at = (std::size_t) (s * kMaxStems + c);
            if (cells[at] && !lastPlayParam_[at]) handle({PadKind::Cell, s, c}, t);
        }
    lastPlayParam_ = cells;
    for (int s = 0; s < size_.songs; ++s)
        if (now[(std::size_t) s] && !lastSongParam_[(std::size_t) s]) handle({PadKind::Song, s, 0}, t);
    for (int s = 0; s < size_.songs; ++s)
        if (stopRows[(std::size_t) s] && !lastStopRowParam_[(std::size_t) s] && t.playing()) stopSong(s, t);
    for (int c = 0; c < size_.columns; ++c)
        if (stopColumns[(std::size_t) c] && !lastStopColumnParam_[(std::size_t) c] && t.playing()) stopPart(c, t);
    if (stop && !lastStopParam_) handle({PadKind::Top, 0, (int) Top::Stop}, t);
    lastSongParam_ = now;
    lastStopRowParam_ = stopRows;
    lastStopColumnParam_ = stopColumns;
    lastStopParam_ = stop;
}

void Setlist::handle(const Pad& pad, const Transport& t) {
    if (pad.kind == PadKind::Cell && !onGrid(pad.row, pad.col)) return;
    if (pad.kind == PadKind::Song && !onGrid(pad.row, 0)) return;
    if (pad.kind == PadKind::Top && pad.col != (int) Top::Stop) {
        pickTop(pad.col);
        return;
    }
    if (!t.playing()) {
        if (pad.kind == PadKind::Top) {
            waitingCount_ = 0;
            return;
        }
        if (waitingCount_ < (int) waiting_.size()) waiting_[(std::size_t) waitingCount_++] = pad;
        playRequests_.fetch_add(1, std::memory_order_relaxed);
        return;
    }
    switch (pad.kind) {
        case PadKind::Song: launchSong(pad.row, t); break;
        case PadKind::Cell: pressStem(pad, t); break;
        case PadKind::Top: stopAll(t); break;
    }
}

PadLayout Setlist::padLayout() const {
    return params.get(kControllerParam, 0.0) >= 1.5 ? PadLayout::Classic : PadLayout::Programmer;
}

std::string Setlist::outletName(int index) const {
    const int mix = mixOutlet();
    if (index >= mix) return fromGroups("Mix", index - mix, 2);
    return fromGroups("Column*", index, 2);
}

void Setlist::deliverMidi(int, const MidiEvent* events, int count) {
    if (!padsOn()) return;
    const auto layout = padLayout();
    for (int i = 0; i < count && fromMidiCount_ < (int) fromMidi_.size(); ++i) {
        Pad p;
        if (padPressed(layout, events[i], p)) fromMidi_[(std::size_t) fromMidiCount_++] = p;
    }
}

int Setlist::collectMidi(int port, MidiEvent* out, int capacity) {
    if (port != 0) return 0;
    const int count = std::min(capacity, lampCount_);
    std::copy(lampOut_.data(), lampOut_.data() + count, out);
    lampCount_ = 0;
    return count;
}

void Setlist::takeOver(Organism& previous) {
    auto* was = dynamic_cast<Setlist*>(&previous);
    if (was == nullptr) return;
    const int rows = std::min(size_.songs, was->size_.songs);
    const int columns = std::min(size_.columns, was->size_.columns);
    const auto kept = [rows](int song) { return song < rows ? song : kNoSong; };
    loader_.seed(was->loader_, rows);
    for (int s = 0; s < rows; ++s) songs_[(std::size_t) s] = was->songs_[(std::size_t) s];
    for (int c = 0; c < columns; ++c) {
        auto& col = cols_[(std::size_t) c];
        auto& from = was->cols_[(std::size_t) c];
        std::swap(col.voices, from.voices);
        col.front = from.front;
        col.queued = kept(from.queued);
        col.queuedStop = from.queuedStop;
        col.queuedAt = from.queuedAt;
        for (auto& v : col.voices)
            if (kept(v->song) == kNoSong) {
                v->song = kNoSong;
                v->gain = v->target = 0.0f;
            }
    }
    due_ = kept(was->due_.song) == kNoSong ? Due{} : was->due_;
    glide_ = was->glide_;
    leadSong_ = kept(was->leadSong_);
    lastSongParam_ = was->lastSongParam_;
    lastStopRowParam_ = was->lastStopRowParam_;
    lastStopColumnParam_ = was->lastStopColumnParam_;
    lastPlayParam_ = was->lastPlayParam_;
    lastStopParam_ = was->lastStopParam_;
    primed_ = was->primed_;
    wasPlaying_ = was->wasPlaying_;
    expectBeat_ = was->expectBeat_;
    pickedGlide_ = was->pickedGlide_;
    pickedFollow_ = was->pickedFollow_;
    seenGlide_ = was->seenGlide_;
    seenFollow_ = was->seenFollow_;
    launchLeft_ = was->launchLeft_;
    lead_.store(was->lead_.load(std::memory_order_relaxed), std::memory_order_relaxed);
    playRequests_.store(was->playRequests_.load(std::memory_order_relaxed), std::memory_order_relaxed);
}

LaunchGrid::Cell Setlist::launchCell(int row, int col) const {
    if (!onGrid(row, col)) return Cell::Empty;
    return showCell_[(std::size_t) (row * kMaxStems + col)].load(std::memory_order_relaxed);
}

LaunchLoops::Found Setlist::foundLoop(int row, int col) const {
    Found out;
    if (!onGrid(row, col)) return out;
    const auto songs = loader_.published();
    const auto& song = songs[(std::size_t) row];
    if (song == nullptr || !song->loaded(col)) return out;
    const auto& part = song->part(col);
    return {part.loopStart, part.loopBeats, true, partBpm(*song, row, col)};
}

LaunchGrid::Row Setlist::launchRow(int row) const {
    Row out;
    if (!onGrid(row, 0)) return out;
    const auto r = (std::size_t) row;
    out.bpm = showBpm_[r].load(std::memory_order_relaxed);
    out.fit = showFit_[r].load(std::memory_order_relaxed);
    out.coming = showComing_[r].load(std::memory_order_relaxed);
    const auto songs = loader_.published();
    if (const auto& song = songs[r]; song != nullptr) {
        if (song->key.confidence >= kTrustedKey) out.key = song->key.camelot;
        if (out.bpm <= 0.0 && song->any()) out.bpm = song->part(masterPart(*song, row)).bpm();
        return out;
    }
    for (int c = 0; c < size_.columns && !out.loading; ++c) out.loading = !params.getText(fileParam(row, c)).empty();
    out.loading = out.loading && !loader_.idle();
    return out;
}

int Setlist::controlValues(ControlVal* out, int capacity) const {
    const ControlVal values[] = {
        {"song", (float) (showLead_.load(std::memory_order_relaxed) + 1), 0.0f, (float) size_.songs},
        {"launch", showLaunch_.load(std::memory_order_relaxed), 0.0f, 1.0f},
        {"glide", showGlide_.load(std::memory_order_relaxed), 0.0f, 1.0f},
    };
    const int n = std::min(capacity, (int) std::size(values));
    std::copy(values, values + n, out);
    return n;
}

}

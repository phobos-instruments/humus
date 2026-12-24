// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Setlist/Setlist.h"

#include "Setlist/SetlistLoopFit.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace hum {

using namespace setlist;

namespace {
constexpr double kSwitchSeconds = 0.012;
constexpr double kJumpBeats = 1.0e-3;
constexpr double kUnitySpeed = 1.0e-4;
constexpr double kSeamInSeconds = 0.001;
constexpr double kSeamOutSeconds = 0.004;

double wrapped(double pos, std::int64_t frames) {
    const double n = (double) frames;
    if (pos < n) return pos;
    return std::fmod(pos, n);
}
}

void Setlist::takeSongs() { loader_.takeFresh(seenGeneration_, songs_); }

void Setlist::shiftPlans(double beats) {
    if (due_.song != kNoSong) due_.at += beats;
    for (auto& col : cols_) col.queuedAt += beats;
    glide_.startBeat += beats;
}

void Setlist::silenceAll() {
    for (auto& col : cols_) {
        col.now().target = 0.0f;
        col.queued = kNoSong;
        col.queuedStop = false;
    }
    due_ = {};
    glide_ = {};
    leadSong_ = kNoSong;
}

void Setlist::process(const float* const*, int, float* const* out, int numOut, int numSamples, const Transport& t) {
    for (int c = 0; c < numOut; ++c)
        if (out[c] != nullptr) std::fill(out[c], out[c] + numSamples, 0.0f);
    takeSongs();
    launchLeft_ = std::max(0.0, launchLeft_ - numSamples / sampleRate_);
    const bool playing = t.playing();
    const double beat0 = t.beats();
    startingNow_ = playing && !wasPlaying_;
    if (playing && wasPlaying_ && expectBeat_ >= 0.0 && std::abs(beat0 - expectBeat_) > kJumpBeats)
        shiftPlans(beat0 - expectBeat_);
    if (!playing && wasPlaying_) silenceAll();
    readParams(t);
    Pad pad;
    while (asked_.take(pad)) handle(pad, t);
    while (withdrawn_.take(pad)) withdraw(pad);
    int stopping = 0;
    while (rowStops_.take(stopping))
        if (playing && onGrid(stopping, 0)) stopSong(stopping, t);
    while (columnStops_.take(stopping))
        if (playing && onGrid(0, stopping)) stopPart(stopping, t);
    for (int i = 0; i < fromMidiCount_; ++i) handle(fromMidi_[(std::size_t) i], t);
    fromMidiCount_ = 0;
    if (startingNow_) {
        const int n = waitingCount_;
        waitingCount_ = 0;
        for (int i = 0; i < n; ++i) handle(waiting_[(std::size_t) i], t);
    }
    const double tempo = t.tempo();
    const double spb = t.samplesPerBeat();
    int done = 0;
    for (;;) {
        if (playing) fireDue(beat0 + done / spb, done);
        if (done >= numSamples) break;
        const double next = playing ? earliestDue() : beat0 + numSamples;
        int until = numSamples;
        if (next < beat0 + numSamples / spb)
            until = std::clamp((int) std::ceil((next - beat0) * spb), done + 1, numSamples);
        render(out, numOut, done, until, tempo);
        done = until;
    }
    if (playing) endSongs(t);
    expectBeat_ = beat0 + (playing ? numSamples / spb : 0.0);
    wasPlaying_ = playing;
    const bool leads = leadsTempo() && leadSong_ != kNoSong && glide_.to > 0.0;
    lead_.store(leads ? glide_.tempoAt(expectBeat_) : 0.0, std::memory_order_relaxed);
    sinceRefresh_ += numSamples / sampleRate_;
    showLaunch_.store(launchLeft_ > 0.0 ? 1.0f : 0.0f, std::memory_order_relaxed);
    lightPads();
    publishView(expectBeat_, tempo);
}

void Setlist::render(float* const* out, int numOut, int from, int to, double tempo) {
    for (int c = 0; c < size_.columns; ++c)
        for (auto& v : cols_[(std::size_t) c].voices)
            if (v->song != kNoSong) renderVoice(*v, c, out, numOut, from, to, tempo);
}

void Setlist::renderVoice(Voice& v, int stem, float* const* out, int numOut, int from, int to, double tempo) {
    const auto& s = songs_[(std::size_t) v.song];
    if (s == nullptr || !s->loaded(stem) || s->part(stem).frames <= 0) {
        if (v.target <= 0.0f) v.song = kNoSong;
        return;
    }
    const auto& tape = *s->stems[(std::size_t) stem];
    const double bpm = partBpm(*s, v.song, stem);
    const double speed = bpm > 0.0 ? tempo / bpm : 1.0;
    const double step = s->rate / sampleRate_;
    const double adv = step * speed;
    const bool loops = (End) (int) params.get("End", 0.0) == End::Loop;
    const bool stretch = follow() == Follow::Stretch;
    const bool engaged = stretch && std::abs(speed - 1.0) > kUnitySpeed && speed <= TapeStretch::kMaxSpeedUp;
    const auto level = (float) params.get("Level", 1.0);
    const auto ramp = (float) (1.0 / (kSwitchSeconds * sampleRate_));
    const int mix = mixOutlet();
    const int left = size_.columnOuts ? 2 * stem : numOut;
    float* mixL = numOut > mix ? out[mix] : nullptr;
    float* mixR = numOut > mix + 1 ? out[mix + 1] : nullptr;
    float* colL = numOut > left ? out[left] : nullptr;
    float* colR = numOut > left + 1 ? out[left + 1] : nullptr;
    const auto region = regionOf(v.song, stem);
    const auto duckStep = (float) (1.0 / (kSeamOutSeconds * sampleRate_));
    const double seamIn = kSeamInSeconds * s->rate, seamOut = kSeamOutSeconds * s->rate;
    v.stretch.setSeam(seamIn, seamOut);
    const auto size = (std::int64_t) tape[0].size();
    const auto at = [size](const std::vector<float>& ch, std::int64_t i) {
        return i < size ? ch[(std::size_t) i] : 0.0f;
    };
    for (int n = from; n < to; ++n) {
        followRegion(v, region, duckStep);
        if (!loops && v.pos >= (double) v.len) {
            v.ended = true;
            break;
        }
        const double pos = wrapped(v.pos, v.len);
        v.pos = pos + adv;
        const auto i0 = (std::int64_t) pos;
        const auto a = v.from + i0;
        const auto b = v.from + (i0 + 1 >= v.len ? 0 : i0 + 1);
        const auto fr = (float) (pos - (double) i0);
        const float seam = seamGain(pos, v.len, seamIn, seamOut);
        float l = (at(tape[0], a) * (1.0f - fr) + at(tape[0], b) * fr) * seam;
        float r = (at(tape[1], a) * (1.0f - fr) + at(tape[1], b) * fr) * seam;
        if (stretch && (engaged || v.stretch.active()))
            v.stretch.play(tape, v.from, v.len, pos, 1, step, speed, engaged, l, r);
        v.gain += std::clamp(v.target - v.gain, -ramp, ramp);
        const float g = v.gain * level * v.duck;
        if (mixL != nullptr) mixL[n] += l * g;
        if (mixR != nullptr) mixR[n] += r * g;
        if (colL != nullptr) colL[n] += l * g;
        if (colR != nullptr) colR[n] += r * g;
    }
    if ((v.target <= 0.0f && v.gain <= 0.0f) || (v.ended && v.target <= 0.0f)) v.song = kNoSong;
}

LoopRegion Setlist::regionOf(int song, int stem) const {
    const auto& s = songs_[(std::size_t) song];
    if (s == nullptr || !s->loaded(stem)) return {};
    const auto& names = slotNames_[(std::size_t) (song * kMaxStems + stem)];
    const auto& part = s->part(stem);
    const double bpm = partBpm(*s, song, stem);
    const double beats = params.get(names.loopBeats, 0.0);
    if (beats > 0.0) return loopRegion(params.get(names.loopStart, 0.0), beats, bpm, s->rate, part.frames);
    return foundRegion(part.loopStart, part.loopBeats, bpm, s->rate, part.frames);
}

void Setlist::followRegion(Voice& v, const LoopRegion& region, float step) {
    if (v.len <= 0) {
        v.from = region.from;
        v.len = region.len;
        v.duck = 1.0f;
        return;
    }
    if (region.from == v.from && region.len == v.len) {
        v.duck = std::min(1.0f, v.duck + step);
        return;
    }
    v.duck -= step;
    if (v.duck > 0.0f) return;
    const double at = (double) v.from + wrapped(v.pos, v.len);
    v.from = region.from;
    v.len = region.len;
    v.pos = wrapped(std::max(0.0, at - (double) region.from), region.len);
    v.duck = 0.0f;
}

void Setlist::endSongs(const Transport& t) {
    const auto end = (End) (int) params.get("End", 0.0);
    if (end == End::Loop) return;
    for (int s = 0; s < size_.songs; ++s) {
        bool ended = false;
        for (const auto& col : cols_) ended = ended || (col.now().song == s && col.now().ended);
        if (!ended) continue;
        for (auto& col : cols_)
            if (col.now().song == s) switchColumn(col, kNoSong, 0.0, false);
        if (end != End::Next) continue;
        for (int step = 1; step <= size_.songs; ++step) {
            const int next = (s + step) % size_.songs;
            if (songs_[(std::size_t) next] == nullptr || !songs_[(std::size_t) next]->any()) continue;
            startingNow_ = true;
            launchSong(next, t, true);
            startingNow_ = false;
            break;
        }
    }
}

void Setlist::publishView(double beat, double tempo) {
    for (int r = 0; r < size_.songs; ++r) showBpm_[(std::size_t) r].store((float) songBpm(r), std::memory_order_relaxed);
    showLead_.store(leadSong_, std::memory_order_relaxed);
    showGlide_.store((float) glide_.progress(beat), std::memory_order_relaxed);
    const double led = lead_.load(std::memory_order_relaxed);
    showTempo_.store((float) (led > 0.0 ? led : tempo), std::memory_order_relaxed);
}

}

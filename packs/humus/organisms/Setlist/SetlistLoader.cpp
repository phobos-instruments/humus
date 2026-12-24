// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Setlist/SetlistLoader.h"

#include <algorithm>
#include <cstddef>

namespace hum::setlist {

SongLoader::SongLoader() : worker_([this] { run(); }) {}

SongLoader::~SongLoader() {
    {
        const std::lock_guard<std::mutex> hold(wantLock_);
        quit_ = true;
    }
    wake_.notify_all();
    worker_.join();
}

void SongLoader::want(const SetPaths& paths) {
    {
        const std::lock_guard<std::mutex> hold(wantLock_);
        if (paths == wanted_) return;
        wanted_ = paths;
        dirty_ = true;
    }
    wake_.notify_all();
}

void SongLoader::seed(const SongLoader& from, int songs) {
    SetPaths paths{};
    {
        const std::lock_guard<std::mutex> hold(from.wantLock_);
        paths = from.wanted_;
    }
    const auto refs = from.published();
    {
        const std::lock_guard<std::mutex> hold(publishLock_);
        for (int s = 0; s < songs && s < kMaxSongs; ++s)
            if (published_[(std::size_t) s] == nullptr) published_[(std::size_t) s] = refs[(std::size_t) s];
        generation_.fetch_add(1, std::memory_order_acq_rel);
    }
    {
        const std::lock_guard<std::mutex> hold(wantLock_);
        for (int s = 0; s < songs && s < kMaxSongs; ++s) {
            knownPaths_[(std::size_t) s] = paths[(std::size_t) s];
            known_[(std::size_t) s] = refs[(std::size_t) s];
        }
        dirty_ = true;
    }
    wake_.notify_all();
}

bool SongLoader::idle() const {
    const std::lock_guard<std::mutex> hold(wantLock_);
    return !dirty_ && !busy_;
}

bool SongLoader::takeFresh(unsigned& seen, SongRefs& into) {
    const unsigned now = generation_.load(std::memory_order_acquire);
    if (now == seen) return false;
    const std::unique_lock<std::mutex> hold(publishLock_, std::try_to_lock);
    if (!hold.owns_lock()) return false;
    into = published_;
    seen = now;
    return true;
}

SongRefs SongLoader::published() const {
    const std::lock_guard<std::mutex> hold(publishLock_);
    return published_;
}

void SongLoader::publish(int song, std::shared_ptr<const Song> fresh) {
    const std::lock_guard<std::mutex> hold(publishLock_);
    auto& slot = published_[(std::size_t) song];
    if (slot != nullptr) retired_.push_back(std::move(slot));
    slot = std::move(fresh);
    generation_.fetch_add(1, std::memory_order_acq_rel);
}

void SongLoader::releaseRetired() {
    const std::lock_guard<std::mutex> hold(publishLock_);
    retired_.erase(std::remove_if(retired_.begin(), retired_.end(),
                                  [](const std::shared_ptr<const Song>& s) { return s.use_count() <= 1; }),
                   retired_.end());
}

void SongLoader::run() {
    for (;;) {
        SetPaths todo;
        SetPaths knownPaths;
        SongRefs known;
        {
            std::unique_lock<std::mutex> hold(wantLock_);
            wake_.wait_for(hold, std::chrono::seconds(1), [this] { return quit_ || dirty_; });
            if (quit_) return;
            busy_ = dirty_;
            if (!dirty_) {
                hold.unlock();
                releaseRetired();
                continue;
            }
            todo = wanted_;
            knownPaths = knownPaths_;
            known = known_;
            dirty_ = false;
        }
        for (int s = 0; s < kMaxSongs; ++s) {
            if (todo[(std::size_t) s] == built_[(std::size_t) s]) continue;
            const bool kept = known[(std::size_t) s] != nullptr && knownPaths[(std::size_t) s] == todo[(std::size_t) s];
            loading_.fetch_add(1, std::memory_order_relaxed);
            publish(s, kept ? known[(std::size_t) s] : readSong(todo[(std::size_t) s]));
            built_[(std::size_t) s] = todo[(std::size_t) s];
            loading_.fetch_sub(1, std::memory_order_relaxed);
            const std::lock_guard<std::mutex> hold(wantLock_);
            if (quit_ || dirty_) break;
        }
        {
            const std::lock_guard<std::mutex> hold(wantLock_);
            busy_ = false;
        }
        releaseRetired();
    }
}

}

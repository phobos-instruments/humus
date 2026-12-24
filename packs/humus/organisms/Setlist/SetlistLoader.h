// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "Setlist/SetlistSong.h"

namespace hum::setlist {

class SongLoader {
public:
    SongLoader();
    ~SongLoader();
    SongLoader(const SongLoader&) = delete;
    SongLoader& operator=(const SongLoader&) = delete;

    void want(const SetPaths& paths);
    void seed(const SongLoader& from, int songs);
    bool takeFresh(unsigned& seen, SongRefs& into);
    SongRefs published() const;
    int loading() const { return loading_.load(std::memory_order_relaxed); }
    unsigned generation() const { return generation_.load(std::memory_order_acquire); }
    bool idle() const;

private:
    void run();
    void publish(int song, std::shared_ptr<const Song> fresh);
    void releaseRetired();

    mutable std::mutex wantLock_;
    std::condition_variable wake_;
    SetPaths wanted_{};
    SetPaths built_{};
    SetPaths knownPaths_{};
    SongRefs known_{};
    bool dirty_ = false, quit_ = false, busy_ = false;

    mutable std::mutex publishLock_;
    SongRefs published_{};
    std::atomic<unsigned> generation_{0};
    std::atomic<int> loading_{0};
    std::vector<std::shared_ptr<const Song>> retired_;

    std::thread worker_;
};

}

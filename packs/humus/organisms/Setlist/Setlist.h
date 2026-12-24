// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

#include "Setlist/SetlistLoader.h"
#include "Setlist/SetlistPads.h"
#include "Setlist/SetlistNames.h"
#include "Setlist/SetlistSize.h"
#include "Setlist/SetlistTempo.h"
#include "common/TapeStretch.h"
#include "hum/Organism.h"
#include "hum/caps/Files.h"
#include "hum/caps/Graph.h"
#include "hum/caps/HostRequests.h"
#include "hum/caps/Launch.h"
#include "hum/caps/Midi.h"
#include "hum/caps/Params.h"
#include "hum/dsp/Mailbox.h"

namespace hum {

class Setlist : public Organism,
                public MidiNode,
                public FileLoader,
                public ControlSource,
                public PortNames,
                public PinKinds,
                public PinsOnParam,
                public StartsTransport,
                public EchoesParams,
                public LaunchGrid,
                public LaunchLoops,
                public LaunchWithdraw,
                public LaunchStops,
                public TakesOver {
public:
    static constexpr int kMaxSongs = setlist::kMaxSongs;
    static constexpr int kMaxStems = setlist::kMaxStems;
    static constexpr int kNoSong = -1;
    enum class Drop { AfterGlide = 0, WithLaunch = 1 };
    enum class Follow { Stretch = 0, Turntable = 1 };
    enum class End { Loop = 0, Stop = 1, Next = 2 };
    enum class Top { Cut, Glide1, Glide2, Glide4, Glide8, Glide16, Follow, Stop };

    explicit Setlist(setlist::Size size);

    setlist::Size size() const { return size_; }
    int mixOutlet() const { return size_.columnOuts ? 2 * size_.columns : 0; }
    int numAudioInputs() const override { return 0; }
    int numAudioOutputs() const override { return mixOutlet() + 2; }
    void prepare(double sampleRate, int maxBlock) override;
    void reset() override;
    void takeOver(Organism& previous) override;
    void process(const float* const* in, int numIn, float* const* out, int numOut, int numSamples,
                 const Transport& transport) override;
    double masterTempo() const override { return lead_.load(std::memory_order_relaxed); }

    int numMidiInputs() const override { return padsOn() ? 1 : 0; }
    int numMidiOutputs() const override { return padsOn() ? 1 : 0; }
    void deliverMidi(int port, const MidiEvent* events, int count) override;
    int collectMidi(int port, MidiEvent* out, int capacity) override;

    void loadFromFile(const std::string& changed) override;
    void loadFrom(const OrganismState& state) override;
    int controlValues(ControlVal* out, int capacity) const override;
    std::string inletName(int) const override { return {}; }
    std::string outletName(int index) const override;
    bool controlOutlet(int) const override { return false; }
    bool pinsFollow(const std::string& param) const override { return param == setlist::kControllerParam; }
    unsigned playRequests() const override { return playRequests_.load(std::memory_order_relaxed); }
    int takeEchoes(Echo* out, int capacity) override;

    int launchRows() const override { return size_.songs; }
    int launchColumns() const override { return size_.columns; }
    Cell launchCell(int row, int col) const override;
    Row launchRow(int row) const override;
    Found foundLoop(int row, int col) const override;
    void pressCell(int row, int col) override { press({setlist::PadKind::Cell, row, col}); }
    void pressRow(int row) override { press({setlist::PadKind::Song, row, 0}); }
    void withdrawCell(int row, int col) override { withdrawn_.post({setlist::PadKind::Cell, row, col}); }
    void stopRow(int row) override { rowStops_.post(row); }
    void stopColumn(int col) override { columnStops_.post(col); }
    double launchGlide() const override { return showGlide_.load(std::memory_order_relaxed); }
    double launchTempo() const override { return showTempo_.load(std::memory_order_relaxed); }

    void press(const setlist::Pad& pad) { asked_.post(pad); }
    bool idle() const { return loader_.idle(); }
    double songBpm(int song) const;

private:
    struct Voice {
        explicit Voice(long seed) : stretch(seed) {}
        int song = kNoSong;
        double pos = 0.0;
        std::int64_t from = 0, len = 0;
        float gain = 0.0f, target = 0.0f, duck = 1.0f;
        bool ended = false;
        TapeStretch stretch;
    };
    struct Column {
        std::array<std::unique_ptr<Voice>, 2> voices;
        int front = 0;
        Voice& now() { return *voices[(std::size_t) front]; }
        Voice& tail() { return *voices[(std::size_t) (1 - front)]; }
        const Voice& now() const { return *voices[(std::size_t) front]; }
        int queued = kNoSong;
        bool queuedStop = false;
        double queuedAt = 0.0;
    };
    struct Due {
        int song = kNoSong;
        double at = 0.0;
    };
    struct Queue {
        int song = kNoSong;
        bool stop = false;
        double at = 0.0;
        bool operator==(const Queue& o) const { return song == o.song && stop == o.stop && at == o.at; }
    };
    struct LastPress {
        bool valid = false;
        setlist::Pad pad;
        Queue before, after;
        setlist::Glide glide;
        int leadSong = kNoSong;
    };
    static Queue queueOf(const Column& c) { return {c.queued, c.queuedStop, c.queuedAt}; }

    void takeSongs();
    void readParams(const Transport& t);
    void handle(const setlist::Pad& pad, const Transport& t);
    void launchSong(int song, const Transport& t, bool dropNow = false);
    void launchStem(int song, int stem, const Transport& t);
    void pressStem(const setlist::Pad& pad, const Transport& t);
    void withdraw(const setlist::Pad& pad);
    void stopAll(const Transport& t);
    void stopSong(int song, const Transport& t);
    void stopPart(int col, const Transport& t);
    int masterPart(const setlist::Song& s, int song) const;
    double partBpm(const setlist::Song& s, int song, int stem) const;
    void pickTop(int button);
    void settlePicks();
    double gridBeat(const Transport& t) const;
    bool anyPlaying() const;
    double earliestDue() const;
    void fireDue(double beat, int at);
    void switchColumn(Column& col, int song, double pos, bool restart);
    double positionOf(int song, int stem) const;
    bool songSounding(int song) const;
    bool padsOn() const { return params.get(setlist::kControllerParam, 0.0) >= 0.5; }
    bool leadsTempo() const { return params.get("Lead", 0.0) >= 0.5; }
    setlist::PadLayout padLayout() const;
    bool onGrid(int row, int col) const { return row >= 0 && col >= 0 && row < size_.songs && col < size_.columns; }
    int glideChoice() const;
    Follow follow() const;
    void render(float* const* out, int numOut, int from, int to, double tempo);
    void renderVoice(Voice& v, int stem, float* const* out, int numOut, int from, int to, double tempo);
    setlist::LoopRegion regionOf(int song, int stem) const;
    static void followRegion(Voice& v, const setlist::LoopRegion& region, float step);
    void endSongs(const Transport& t);
    void lightPads();
    void echo(const char* param, double value);
    void publishView(double beat, double tempo);
    void shiftPlans(double beats);
    void silenceAll();

    setlist::Size size_;
    setlist::SongLoader loader_;
    setlist::SongRefs songs_{};
    unsigned seenGeneration_ = 0;
    std::array<Column, kMaxStems> cols_{};
    std::array<bool, kMaxSongs> lastSongParam_{};
    std::array<bool, kMaxSongs> lastStopRowParam_{};
    std::array<bool, kMaxStems> lastStopColumnParam_{};
    std::array<setlist::SlotNames, kMaxSongs * kMaxStems> slotNames_;
    std::array<bool, kMaxSongs * kMaxStems> lastPlayParam_{};
    bool lastStopParam_ = false, primed_ = false, wasPlaying_ = false;
    double expectBeat_ = -1.0;
    Due due_;
    setlist::Glide glide_;
    int leadSong_ = kNoSong;
    int pickedGlide_ = -1, pickedFollow_ = -1;
    int seenGlide_ = -1, seenFollow_ = -1;
    bool startingNow_ = false;

    Mailbox<setlist::Pad, 64> asked_;
    Mailbox<setlist::Pad, 16> withdrawn_;
    Mailbox<int, 16> rowStops_;
    Mailbox<int, 16> columnStops_;
    LastPress lastPress_;
    std::array<setlist::Pad, 64> fromMidi_{};
    int fromMidiCount_ = 0;
    std::array<setlist::Pad, 16> waiting_{};
    int waitingCount_ = 0;

    setlist::LampBoard lamps_;
    std::array<MidiEvent, 256> lampOut_{};
    int lampCount_ = 0;
    double sinceRefresh_ = 0.0;
    double launchLeft_ = 0.0;

    Mailbox<Echo, 32> echoes_;
    std::atomic<double> lead_{0.0};
    std::atomic<unsigned> playRequests_{0};
    std::array<std::atomic<Cell>, setlist::kMaxSongs * setlist::kMaxStems> showCell_{};
    std::array<std::atomic<Fit>, kMaxSongs> showFit_{};
    std::array<std::atomic<bool>, kMaxSongs> showComing_{};
    std::array<std::atomic<float>, kMaxSongs> showBpm_{};
    std::atomic<int> showLead_{kNoSong};
    std::atomic<float> showGlide_{1.0f};
    std::atomic<float> showTempo_{0.0f};
    std::atomic<float> showLaunch_{0.0f};
};

}

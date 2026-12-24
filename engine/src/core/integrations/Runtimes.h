// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "core/integrations/Program.h"
#include "core/integrations/Session.h"
#include "core/json/Json.h"

namespace hum::integrations {

struct Launch {
    std::vector<std::string> argv;
    std::string folder;
    double idleSeconds = 300.0;
    std::vector<std::string> permissions;
    std::function<bool(const std::string& permission)> granted;
    json::Value hello;
};

class Runtimes {
public:
    using Resolve = std::function<bool(const std::string& id, Launch& launch, std::string& error)>;
    using HumusCall = std::function<void(const std::string& id, const std::string& operation, const json::Value& arguments,
                                         Session::Reply reply)>;
    using Clock = std::function<double()>;
    using Log = std::function<void(const std::string& id, const std::string& line)>;

    struct Limits {
        std::size_t mostRunning = 8;
        std::size_t crashesToRest = 3;
        double crashWindowSeconds = 60.0;
        double openSeconds = 30.0;
        double cancelGraceSeconds = 5.0;
        Program::Timing timing;
    };

    Runtimes(Program::Post post, Resolve resolve, HumusCall humus, Clock clock, Log log, Limits limits);
    ~Runtimes();

    std::int64_t run(const std::string& id, const std::string& command, json::Value input, json::Value target,
                     Session::Progress progress, Session::Done done);
    void cancel(std::int64_t call);
    void tick();
    void stop(const std::string& id);
    void wake(const std::string& id);
    void settingsChanged(const std::string& id, json::Value settings);
    void setOnChange(std::function<void()> changed) { onChange_ = std::move(changed); }

    bool running(const std::string& id) const { return live_.count(id) != 0; }
    bool resting(const std::string& id) const { return resting_.count(id) != 0; }
    std::size_t runningCount() const { return live_.size(); }
    bool busy() const { return !live_.empty() || !leaving_.empty(); }

private:
    struct Entry;
    struct Handle {
        std::string id;
        std::int64_t call = 0;
    };
    struct Cancel {
        std::string id;
        std::int64_t call = 0;
        double deadline = 0.0;
    };

    Entry* start(const std::string& id, std::string& why);
    bool makeRoom();
    bool idle(const Entry& e) const;
    void stopEntry(const std::string& id, const std::string& reason);
    void ended(std::uint64_t serial, int code, const std::string& why);
    void callHumus(const std::string& id, const std::string& operation, const json::Value& arguments, Session::Reply reply);
    void noteCrash(const std::string& id);
    void touch(const std::string& id);
    void changed();

    Program::Post post_;
    Resolve resolve_;
    HumusCall humus_;
    Clock clock_;
    Log log_;
    Limits limits_;
    std::function<void()> onChange_;
    std::map<std::string, std::unique_ptr<Entry>> live_;
    std::map<std::uint64_t, std::unique_ptr<Entry>> leaving_;
    std::map<std::string, std::deque<double>> crashes_;
    std::set<std::string> resting_;
    std::map<std::int64_t, Handle> handles_;
    std::vector<Cancel> cancels_;
    std::int64_t nextHandle_ = 1;
    std::uint64_t nextSerial_ = 1;
    bool closing_ = false;
};

}

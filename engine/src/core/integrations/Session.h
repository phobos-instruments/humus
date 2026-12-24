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
#include <string_view>

#include "core/json/Json.h"

namespace hum::integrations {

inline constexpr const char* kCancelledCall = "cancelled";
inline constexpr const char* kStoppedCall = "the integration was stopped";
inline constexpr double kUnknownFraction = -1.0;

struct Outcome {
    bool ok = false;
    std::string text;
    json::Value structured;
    std::string error;
};

class Session {
public:
    using Send = std::function<void(std::string line)>;
    using Progress = std::function<void(double fraction, const std::string& message)>;
    using Done = std::function<void(Outcome)>;
    using Reply = std::function<void(const std::string& answer, bool isError)>;
    using HumusCall = std::function<void(const std::string& operation, const json::Value& arguments, Reply reply)>;
    using Log = std::function<void(const std::string& line)>;
    using Opened = std::function<void(const std::string& error)>;

    static constexpr std::size_t kMostWaitingCalls = 64;

    Session(Send send, HumusCall humusCall, Log log);
    ~Session();

    void open(json::Value hello, Opened opened);
    std::int64_t run(const std::string& command, json::Value input, json::Value target, Progress progress, Done done);
    void cancel(std::int64_t call, const std::string& reason);
    void settingsChanged(json::Value settings);
    void receive(std::string_view line);
    void end(const std::string& why);

    bool open() const { return state_ == State::Open; }
    bool ended() const { return state_ == State::Ended; }
    std::size_t running() const { return calls_.size(); }
    std::size_t humusCallsWaiting() const { return humusWaiting_; }
    bool cancelling(std::int64_t call) const { return cancelled_.count(call) != 0; }

private:
    enum class State { Closed, Opening, Open, Ended };

    struct Call {
        std::string line;
        Progress progress;
        Done done;
        bool sent = false;
    };

    void answered(std::int64_t id, const json::Value& result, const json::Value& error);
    void request(const json::Value& id, const std::string& method, const json::Value& params);
    void notified(const std::string& method, const json::Value& params);
    void opened(const json::Value& error);

    Send send_;
    HumusCall humusCall_;
    Log log_;
    Opened onOpen_;
    State state_ = State::Closed;
    std::int64_t openId_ = 0;
    std::int64_t nextId_ = 1;
    std::map<std::int64_t, Call> calls_;
    std::set<std::int64_t> cancelled_;
    std::size_t humusWaiting_ = 0;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
};

}

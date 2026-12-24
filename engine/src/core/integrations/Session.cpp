// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/Session.h"

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/integrations/Wire.h"

namespace hum::integrations {

namespace {

using json::Value;

Outcome failed(std::string why) {
    Outcome o;
    o.error = std::move(why);
    return o;
}

double fractionOf(const Value& params) {
    const double done = params["progress"].number();
    const double total = params["total"].number();
    return total > 0.0 ? std::clamp(done / total, 0.0, 1.0) : kUnknownFraction;
}

}

Session::Session(Send send, HumusCall humusCall, Log log)
    : send_(std::move(send)), humusCall_(std::move(humusCall)), log_(std::move(log)) {}

Session::~Session() { *alive_ = false; }

void Session::open(Value hello, Opened opened) {
    onOpen_ = std::move(opened);
    state_ = State::Opening;
    openId_ = nextId_++;
    send_(wire::request(openId_, wire::kInitialize, std::move(hello)));
}

std::int64_t Session::run(const std::string& command, Value input, Value target, Progress progress, Done done) {
    if (state_ == State::Ended || state_ == State::Closed) {
        if (done) done(failed("the integration is not running"));
        return 0;
    }
    const auto id = nextId_++;
    Value params = Value::fromMembers({{"name", Value::fromString(command)},
                                       {"arguments", input.isNull() ? Value::fromMembers({}) : std::move(input)},
                                       {"_meta", Value::fromMembers({{"progressToken", Value::fromInt(id)},
                                                                     {"target", std::move(target)}})}});
    Call call{wire::request(id, wire::kCall, std::move(params)), std::move(progress), std::move(done)};
    if (state_ == State::Open) {
        send_(call.line);
        call.sent = true;
    }
    calls_.emplace(id, std::move(call));
    return id;
}

void Session::cancel(std::int64_t id, const std::string& reason) {
    const auto it = calls_.find(id);
    if (it == calls_.end()) return;
    auto done = std::move(it->second.done);
    if (it->second.sent) {
        cancelled_.insert(id);
        send_(wire::notification(wire::kCancelled, Value::fromMembers({{"requestId", Value::fromInt(id)},
                                                                        {"reason", Value::fromString(reason)}})));
    }
    calls_.erase(it);
    if (done) done(failed(kCancelledCall));
}

void Session::settingsChanged(Value settings) {
    if (state_ == State::Open)
        send_(wire::notification(wire::kSettingsChanged, Value::fromMembers({{"settings", std::move(settings)}})));
}

void Session::receive(std::string_view line) {
    if (state_ == State::Ended) return;
    const auto m = wire::read(line);
    switch (m.kind) {
    case wire::Message::Kind::Response:
        if (m.id.kind() == Value::Kind::Int) answered((std::int64_t) m.id.number(), m.result, m.error);
        return;
    case wire::Message::Kind::Request:
        request(m.id, m.method, m.params);
        return;
    case wire::Message::Kind::Notification:
        notified(m.method, m.params);
        return;
    case wire::Message::Kind::Broken:
        if (log_) log_("a message Humus could not read: " + m.why);
        return;
    }
}

void Session::end(const std::string& why) {
    if (state_ == State::Ended) return;
    const bool wasOpening = state_ == State::Opening;
    state_ = State::Ended;
    auto calls = std::move(calls_);
    calls_.clear();
    cancelled_.clear();
    if (wasOpening && onOpen_) std::exchange(onOpen_, nullptr)(why);
    for (auto& [id, call] : calls)
        if (call.done) call.done(failed(why));
}

void Session::opened(const Value& error) {
    if (!error.isNull()) {
        end("it refused to start: " + error["message"].text());
        return;
    }
    state_ = State::Open;
    send_(wire::notification(wire::kInitialized, {}));
    for (auto& [id, call] : calls_)
        if (!call.sent) {
            send_(call.line);
            call.sent = true;
        }
    if (onOpen_) std::exchange(onOpen_, nullptr)({});
}

void Session::answered(std::int64_t id, const Value& result, const Value& error) {
    if (state_ == State::Opening && id == openId_) {
        opened(error);
        return;
    }
    if (cancelled_.erase(id) != 0) return;
    const auto it = calls_.find(id);
    if (it == calls_.end()) return;
    auto done = std::move(it->second.done);
    calls_.erase(it);
    Outcome o;
    if (!error.isNull()) {
        o.error = error["message"].text();
    } else {
        o.text = wire::resultText(result);
        o.structured = result["structuredContent"];
        o.ok = !result["isError"].truthy();
        if (!o.ok) o.error = o.text;
    }
    if (done) done(std::move(o));
}

void Session::request(const Value& id, const std::string& method, const Value& params) {
    if (method == wire::kPing) {
        send_(wire::reply(id, {}));
        return;
    }
    if (method != wire::kCall) {
        send_(wire::failure(id, wire::kNoSuchMethod, "Humus does not answer " + method));
        return;
    }
    if (state_ != State::Open) {
        send_(wire::failure(id, wire::kInvalidRequest, "call Humus after initialize"));
        return;
    }
    if (humusWaiting_ >= kMostWaitingCalls) {
        send_(wire::failure(id, wire::kBusy, "Humus is still busy with 64 of this integration's calls; wait for answers"));
        return;
    }
    const auto operation = params["name"].text();
    if (operation.empty()) {
        send_(wire::failure(id, wire::kBadParams, "tools/call needs a name"));
        return;
    }
    ++humusWaiting_;
    humusCall_(operation, params["arguments"], [this, alive = alive_, id](const std::string& answer, bool isError) {
        if (!*alive) return;
        --humusWaiting_;
        if (state_ != State::Ended) send_(wire::reply(id, wire::textResult(answer, isError)));
    });
}

void Session::notified(const std::string& method, const Value& params) {
    if (method == wire::kProgress) {
        const auto token = params["progressToken"];
        if (token.kind() != Value::Kind::Int) return;
        const auto it = calls_.find((std::int64_t) token.number());
        if (it != calls_.end() && it->second.progress) it->second.progress(fractionOf(params), params["message"].text());
        return;
    }
    if (method == wire::kLog && log_) {
        const auto& data = params["data"];
        log_(data.isString() ? data.text() : json::write(data));
    }
}

}

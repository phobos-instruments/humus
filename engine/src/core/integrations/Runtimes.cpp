// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/Runtimes.h"

#include <algorithm>
#include <cstdint>
#include <utility>

#include "core/api/HumusApi.h"
#include "core/integrations/IntegrationManifest.h"

namespace hum::integrations {

namespace {

constexpr const char* kClosing = "Humus is closing";
constexpr const char* kRunCommandOperation = "run_command";

Outcome failed(std::string why) {
    Outcome o;
    o.error = std::move(why);
    return o;
}

std::string seconds(double s) { return std::to_string((long long) s); }

std::string endedText(int code, const std::string& why, const std::string& lastError) {
    std::string text = !why.empty() ? why : "it stopped unexpectedly (exit code " + std::to_string(code) + ")";
    if (!lastError.empty()) text += ": " + lastError;
    return text;
}

bool listed(const std::vector<std::string>& list, const std::string& item) {
    return std::find(list.begin(), list.end(), item) != list.end();
}

}

struct Runtimes::Entry {
    std::string id;
    std::uint64_t serial = 0;
    Launch launch;
    std::unique_ptr<Program> program;
    std::unique_ptr<Session> session;
    double startedAt = 0.0;
    double lastUsed = 0.0;
    bool asked = false;
};

Runtimes::Runtimes(Program::Post post, Resolve resolve, HumusCall humus, Clock clock, Log log, Limits limits)
    : post_(std::move(post)), resolve_(std::move(resolve)), humus_(std::move(humus)), clock_(std::move(clock)),
      log_(std::move(log)), limits_(limits) {}

Runtimes::~Runtimes() {
    closing_ = true;
    onChange_ = nullptr;
    auto live = std::move(live_);
    auto leaving = std::move(leaving_);
    for (auto& [id, e] : live) e->session->end(kClosing);
    for (auto& [serial, e] : leaving) e->session->end(kClosing);
}

std::int64_t Runtimes::run(const std::string& id, const std::string& command, json::Value input, json::Value target,
                           Session::Progress progress, Session::Done done) {
    if (closing_) {
        if (done) done(failed(kClosing));
        return 0;
    }
    if (resting(id)) {
        if (done)
            done(failed("it stopped working " + std::to_string(limits_.crashesToRest)
                        + " times in a minute and rests until it is switched back on in the Integrations settings"));
        return 0;
    }
    Entry* e = nullptr;
    if (const auto it = live_.find(id); it != live_.end()) e = it->second.get();
    if (e == nullptr) {
        std::string why;
        e = start(id, why);
        if (e == nullptr) {
            if (done) done(failed(why));
            return 0;
        }
    }
    e->lastUsed = clock_();
    const auto handle = nextHandle_++;
    const auto call = e->session->run(command, std::move(input), std::move(target), std::move(progress),
                                      [this, handle, id, done = std::move(done)](Outcome o) {
                                          handles_.erase(handle);
                                          touch(id);
                                          if (done) done(std::move(o));
                                      });
    if (call == 0) return 0;
    handles_[handle] = {id, call};
    return handle;
}

void Runtimes::cancel(std::int64_t handle) {
    const auto it = handles_.find(handle);
    if (it == handles_.end()) return;
    const auto [id, call] = it->second;
    const auto live = live_.find(id);
    if (live == live_.end()) return;
    Session& session = *live->second->session;
    session.cancel(call, "cancelled in Humus");
    if (session.cancelling(call)) cancels_.push_back({id, call, clock_() + limits_.cancelGraceSeconds});
}

void Runtimes::tick() {
    const double now = clock_();
    std::vector<std::pair<std::string, std::string>> stops;
    for (const auto& [id, e] : live_) {
        if (!e->session->open()) {
            if (now - e->startedAt >= limits_.openSeconds)
                stops.emplace_back(id, "it did not answer within " + seconds(limits_.openSeconds) + " seconds of starting");
        } else if (idle(*e) && now - e->lastUsed >= e->launch.idleSeconds) {
            stops.emplace_back(id, kStoppedCall);
        }
    }
    for (const auto& c : cancels_) {
        const auto it = live_.find(c.id);
        if (it != live_.end() && now >= c.deadline && it->second->session->cancelling(c.call))
            stops.emplace_back(c.id, "it did not stop a cancelled call within " + seconds(limits_.cancelGraceSeconds) + " seconds");
    }
    cancels_.erase(std::remove_if(cancels_.begin(), cancels_.end(), [&](const Cancel& c) {
                       const auto it = live_.find(c.id);
                       return it == live_.end() || now >= c.deadline || !it->second->session->cancelling(c.call);
                   }),
                   cancels_.end());
    for (const auto& [id, reason] : stops) stopEntry(id, reason);
}

void Runtimes::stop(const std::string& id) { stopEntry(id, kStoppedCall); }

void Runtimes::settingsChanged(const std::string& id, json::Value settings) {
    if (const auto it = live_.find(id); it != live_.end()) it->second->session->settingsChanged(std::move(settings));
}

void Runtimes::wake(const std::string& id) {
    resting_.erase(id);
    crashes_.erase(id);
}

Runtimes::Entry* Runtimes::start(const std::string& id, std::string& why) {
    if (live_.size() >= limits_.mostRunning && !makeRoom()) {
        why = std::to_string(limits_.mostRunning) + " integrations are already working; try again when one of them finishes";
        return nullptr;
    }
    Launch launch;
    if (!resolve_(id, launch, why)) return nullptr;
    auto entry = std::make_unique<Entry>();
    Entry* e = entry.get();
    e->id = id;
    e->serial = nextSerial_++;
    e->launch = std::move(launch);
    e->startedAt = e->lastUsed = clock_();
    e->program = std::make_unique<Program>(
        post_, [e](std::string line) { e->session->receive(line); },
        [this, serial = e->serial](int code, std::string reason) { ended(serial, code, reason); }, limits_.timing);
    e->session = std::make_unique<Session>(
        [e](std::string line) { e->program->send(std::move(line)); },
        [this, id](const std::string& op, const json::Value& args, Session::Reply reply) { callHumus(id, op, args, std::move(reply)); },
        [this, id](const std::string& line) {
            if (log_) log_(id, line);
        });
    if (!e->program->start(e->launch.argv, e->launch.folder, why)) return nullptr;
    auto hello = e->launch.hello.isObject() ? e->launch.hello : json::Value::fromMembers({});
    hello.set("protocolVersion", json::Value::fromString(kProtocolVersion));
    live_[id] = std::move(entry);
    e->session->open(std::move(hello), [this, id](const std::string& error) {
        if (!error.empty()) stopEntry(id, error);
    });
    changed();
    return e;
}

bool Runtimes::makeRoom() {
    const Entry* idlest = nullptr;
    for (const auto& [id, e] : live_)
        if (idle(*e) && e->session->open() && (idlest == nullptr || e->lastUsed < idlest->lastUsed)) idlest = e.get();
    if (idlest == nullptr) return false;
    if (log_) log_(idlest->id, "stopped to make room for another integration");
    stopEntry(idlest->id, kStoppedCall);
    return true;
}

bool Runtimes::idle(const Entry& e) const {
    if (e.session->running() != 0 || e.session->humusCallsWaiting() != 0) return false;
    for (const auto& c : cancels_)
        if (c.id == e.id && e.session->cancelling(c.call)) return false;
    return true;
}

void Runtimes::stopEntry(const std::string& id, const std::string& reason) {
    const auto it = live_.find(id);
    if (it == live_.end()) return;
    auto entry = std::move(it->second);
    live_.erase(it);
    entry->asked = true;
    Entry* e = entry.get();
    leaving_[e->serial] = std::move(entry);
    e->session->end(reason);
    e->program->stop();
    changed();
}

void Runtimes::ended(std::uint64_t serial, int code, const std::string& why) {
    std::unique_ptr<Entry> entry;
    if (const auto it = leaving_.find(serial); it != leaving_.end()) {
        entry = std::move(it->second);
        leaving_.erase(it);
    } else {
        for (auto l = live_.begin(); l != live_.end(); ++l)
            if (l->second->serial == serial) {
                entry = std::move(l->second);
                live_.erase(l);
                break;
            }
    }
    if (entry == nullptr) return;
    if (!entry->asked) {
        const bool fault = code != 0 || !why.empty() || entry->session->running() != 0 || !entry->session->open();
        const auto text = endedText(code, why, entry->program->lastError());
        if (log_) log_(entry->id, text);
        entry->session->end(text);
        if (fault) noteCrash(entry->id);
    }
    changed();
}

void Runtimes::callHumus(const std::string& id, const std::string& operation, const json::Value& arguments,
                         Session::Reply reply) {
    const auto it = live_.find(id);
    if (it == live_.end()) return;
    const auto* op = api::humusApi().find(operation);
    if (op == nullptr) {
        reply("error: Humus has no operation named " + operation, true);
        return;
    }
    if (!listed(it->second->launch.permissions, op->permission)) {
        reply(permissionRefusal(operation, op->permission), true);
        return;
    }
    if (const auto& granted = it->second->launch.granted; granted && !granted(op->permission)) {
        reply(permissionSwitchedOff(operation, op->permission), true);
        return;
    }
    if (operation == kRunCommandOperation && arguments["integration"].text() == id) {
        reply("error: an integration cannot run its own commands through Humus; it would wait on itself", true);
        return;
    }
    touch(id);
    humus_(id, operation, arguments, [this, id, reply = std::move(reply)](const std::string& answer, bool isError) {
        touch(id);
        reply(answer, isError);
    });
}

void Runtimes::noteCrash(const std::string& id) {
    auto& times = crashes_[id];
    const double now = clock_();
    times.push_back(now);
    while (!times.empty() && now - times.front() > limits_.crashWindowSeconds) times.pop_front();
    if (times.size() < limits_.crashesToRest) return;
    resting_.insert(id);
    if (log_) log_(id, "it stopped working " + std::to_string(times.size()) + " times in a minute and rests until switched back on");
}

void Runtimes::touch(const std::string& id) {
    if (const auto it = live_.find(id); it != live_.end()) it->second->lastUsed = clock_();
}

void Runtimes::changed() {
    if (onChange_) onChange_();
}

}

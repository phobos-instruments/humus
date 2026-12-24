// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/ToolProvider.h"

#include <cstdint>
#include <filesystem>
#include <system_error>
#include <utility>

#include "core/integrations/ToolCalls.h"
#include "hum/FileBytes.h"

namespace hum::integrations {

namespace {

bool fileThere(const std::string& path) {
    std::error_code ec;
    return !path.empty() && std::filesystem::is_regular_file(utf8Path(path), ec);
}

std::vector<std::string> namedFiles(const Outcome& o) {
    std::vector<std::string> files;
    if (o.structured["files"].isArray()) {
        for (const auto& f : o.structured["files"].items())
            if (f.isString()) files.push_back(f.text());
        return files;
    }
    if (o.structured["file"].isString()) return {o.structured["file"].text()};
    std::string line;
    for (const char c : o.text + "\n") {
        if (c != '\n' && c != '\r') {
            line += c;
            continue;
        }
        if (!line.empty()) files.push_back(line);
        line.clear();
    }
    return files;
}

json::Value targetFor(const char* on, Service service, const std::string& folder) {
    auto t = json::Value::fromMembers({{"on", json::Value::fromString(on)},
                                       {"service", json::Value::fromString(std::string(serviceName(service)))}});
    if (!folder.empty()) t.set("folder", json::Value::fromString(folder));
    return t;
}

}

ToolProvider::ToolProvider(ProviderInfo info, std::vector<ToolOfferSpec> offers, bool programFound)
    : info_(std::move(info)), offers_(std::move(offers)), programFound_(programFound) {}

const ToolOfferSpec* ToolProvider::offerFor(Service service) const {
    for (const auto& o : offers_)
        if (o.service == service) return &o;
    return nullptr;
}

bool ToolProvider::provides(Service service, Want) const { return offerFor(service) != nullptr; }

std::vector<std::string> ToolProvider::hints(Service service) const {
    const auto* o = offerFor(service);
    return o == nullptr ? std::vector<std::string>{} : o->hints;
}

json::Value ToolProvider::inputFor(const Ask& ask, const ToolOfferSpec& offer) {
    const auto folded = foldUndeclared(ask, offer.hints);
    auto input = json::Value::fromMembers({});
    if (takesFiles(offer.service)) {
        json::Value::Items files;
        for (const auto& f : folded.files) files.push_back(json::Value::fromString(f));
        input.set("files", json::Value::fromItems(std::move(files)));
    } else {
        input.set("text", json::Value::fromString(folded.text));
    }
    for (const auto& [name, value] : folded.hints.members()) input.set(name, value);
    return input;
}

Answer ToolProvider::answerFrom(const Outcome& o, Service service) {
    if (!o.ok) {
        if (o.error == kCancelledCall) return failedAnswer(Failure::Stopped);
        return failedAnswer(Failure::ProgramFailed, o.error.empty() ? o.text : o.error);
    }
    Answer a;
    if (!answersFiles(service)) {
        a.text = o.structured["text"].isString() ? o.structured["text"].text() : o.text;
        if (a.text.empty()) return failedAnswer(Failure::NoResult);
        return a;
    }
    for (const auto& f : namedFiles(o)) {
        if (!fileThere(f)) return failedAnswer(Failure::NoResult, f);
        a.files.push_back(f);
    }
    if (a.files.empty()) return failedAnswer(Failure::NoResult);
    return a;
}

State ToolProvider::stateFrom(const Outcome& o) {
    if (!o.ok) return {Readiness::Failed, o.error.empty() ? o.text : o.error};
    const auto& named = o.structured["state"];
    if (!named.isString()) return {Readiness::Ready, o.text};
    const auto readiness = readinessNamed(named.text());
    if (!readiness) return {Readiness::Failed, "unknown state " + named.text()};
    return {*readiness, o.structured["detail"].text()};
}

StopAsk ToolProvider::ask(const Ask& ask, AskProgress progress, AskDone done) const {
    const auto* offer = offerFor(ask.service);
    if (offer == nullptr) {
        if (done) done(failedAnswer(Failure::NotOffered));
        return {};
    }
    if (!programFound_) {
        if (done) done(failedAnswer(Failure::NoProgram));
        return {};
    }
    const auto service = ask.service;
    const std::int64_t call = ToolCalls::instance().run(
        info_.integration, offer->tool, inputFor(ask, *offer), targetFor(kServiceTarget, service, ask.folder),
        [progress](double fraction, const std::string& message) {
            if (progress) progress(fraction, message);
        },
        [done, service](Outcome o) {
            if (done) done(answerFrom(o, service));
        });
    return [call] { ToolCalls::instance().cancel(call); };
}

void ToolProvider::check(Service service, StateDone done) const {
    if (done == nullptr) return;
    const auto* offer = offerFor(service);
    if (!programFound_) {
        done({Readiness::NoProgram, {}});
        return;
    }
    if (offer == nullptr || offer->check.empty()) {
        done({Readiness::Ready, {}});
        return;
    }
    ToolCalls::instance().run(info_.integration, offer->check, json::Value::fromMembers({}),
                              targetFor(kCheckTarget, service, {}), {},
                              [done](Outcome o) { done(stateFrom(o)); });
}

}

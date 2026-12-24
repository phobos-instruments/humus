// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/ModelDownloads.h"

#include <utility>

#include "core/integrations/Contributes.h"
#include "core/integrations/Session.h"
#include "core/json/Json.h"
#include "gui/integrations/IntegrationRuntime.h"
#include "gui/integrations/IntegrationSettings.h"

namespace hum::integrations {

namespace {

void rememberHere(const std::string& integration, const std::string& setting, const std::string& option) {
    auto options = IntegrationSettings::cachedOptions(integration, setting);
    for (auto& o : options)
        if (o.value == option) {
            o.downloaded = Downloaded::Yes;
            o.bytes = 0.0;
        }
    IntegrationSettings::cacheOptions(integration, setting, options);
}

}

ModelDownloads::~ModelDownloads() { *alive_ = false; }

void ModelDownloads::start(const std::string& integration, const std::string& setting, const std::string& command, const std::string& option) {
    const Key key{integration, setting, option};
    if (command.empty() || downloads_[key].running) return;
    downloads_[key] = ModelDownload{true};
    const auto call = runtime_.run(
        integration, command, json::Value::fromMembers({{"option", json::Value::fromString(option)}}),
        json::Value::fromMembers({{"on", json::Value::fromString(kOnSettings)}}),
        [this, alive = alive_, key](double fraction, const std::string&) {
            if (!*alive || !downloads_[key].running) return;
            downloads_[key].fraction = fraction;
            news_->sendChangeMessage();
        },
        [this, alive = alive_, key](const Outcome& o) {
            if (*alive) ended(key, o.ok, o.error);
        });
    if (auto& d = downloads_[key]; d.running) d.call = call;
    news_->sendChangeMessage();
}

void ModelDownloads::ended(const Key& key, bool ok, const std::string& error) {
    auto& d = downloads_[key];
    d = {};
    if (ok) {
        rememberHere(std::get<0>(key), std::get<1>(key), std::get<2>(key));
        ++finished_;
    } else if (error != kCancelledCall && error != kStoppedCall) {
        d.problem = error;
    }
    news_->sendChangeMessage();
}

void ModelDownloads::stop(const std::string& integration, const std::string& setting, const std::string& option) {
    if (const auto it = downloads_.find({integration, setting, option}); it != downloads_.end() && it->second.running)
        runtime_.cancel(it->second.call);
}

const ModelDownload* ModelDownloads::find(const std::string& integration, const std::string& setting, const std::string& option) const {
    const auto it = downloads_.find({integration, setting, option});
    return it == downloads_.end() ? nullptr : &it->second;
}

}

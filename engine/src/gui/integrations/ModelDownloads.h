// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <tuple>

#include <juce_events/juce_events.h>

namespace hum::integrations {

class IntegrationRuntime;

struct ModelDownload {
    bool running = false;
    double fraction = -1.0;
    std::string problem;
    std::int64_t call = 0;
};

class ModelDownloads {
public:
    explicit ModelDownloads(IntegrationRuntime& runtime) : runtime_(runtime) {}
    ~ModelDownloads();
    ModelDownloads(const ModelDownloads&) = delete;
    ModelDownloads& operator=(const ModelDownloads&) = delete;

    void start(const std::string& integration, const std::string& setting, const std::string& command, const std::string& option);
    void stop(const std::string& integration, const std::string& setting, const std::string& option);
    const ModelDownload* find(const std::string& integration, const std::string& setting, const std::string& option) const;
    int finished() const { return finished_; }
    std::shared_ptr<juce::ChangeBroadcaster> news() const { return news_; }

private:
    using Key = std::tuple<std::string, std::string, std::string>;

    void ended(const Key& key, bool ok, const std::string& error);

    IntegrationRuntime& runtime_;
    std::map<Key, ModelDownload> downloads_;
    std::shared_ptr<juce::ChangeBroadcaster> news_ = std::make_shared<juce::ChangeBroadcaster>();
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
    int finished_ = 0;
};

}

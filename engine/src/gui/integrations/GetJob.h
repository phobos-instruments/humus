// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "core/integrations/Provider.h"

namespace hum::integrations {

class GetJob final : public Context {
public:
    GetJob(std::shared_ptr<const Provider> provider, GetRequest request);
    ~GetJob() override;

    void stop() { stop_.store(true); }
    bool finished() const { return done_.load(); }
    double fraction() const { return fraction_.load(); }
    const GetResult& result() const { return result_; }
    const GetRequest& request() const { return request_; }
    const ProviderInfo& provider() const { return info_; }

    bool stopped() const override { return stop_.load(); }
    void progress(double fraction) override { fraction_.store(fraction); }
    ProgramRun runProgram(const std::vector<std::string>& argv, double timeoutSeconds,
                          const LineSink& onLine) override;

private:
    std::shared_ptr<const Provider> provider_;
    ProviderInfo info_;
    GetRequest request_;
    GetResult result_;
    std::atomic<bool> stop_{false};
    std::atomic<bool> done_{false};
    std::atomic<double> fraction_{-1.0};
    std::thread worker_;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/GetJob.h"

#include <utility>

#include "gui/integrations/ProgramRunner.h"

namespace hum::integrations {

GetJob::GetJob(std::shared_ptr<const Provider> provider, GetRequest request)
    : provider_(std::move(provider)), info_(provider_->info()), request_(std::move(request)) {
    worker_ = std::thread([this] {
        result_ = provider_->get(request_, *this);
        done_.store(true);
    });
}

GetJob::~GetJob() {
    stop();
    if (worker_.joinable()) worker_.join();
}

ProgramRun GetJob::runProgram(const std::vector<std::string>& argv, double timeoutSeconds, const LineSink& onLine) {
    return runChildProgram(argv, timeoutSeconds, [this] { return stopped(); }, onLine);
}

}

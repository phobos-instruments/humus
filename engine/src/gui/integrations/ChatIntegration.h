// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <memory>
#include <string>
#include <utility>

#include "gui/integrations/BuiltIn.h"
#include "gui/integrations/ChatProvider.h"

namespace hum::integrations {

class IntegrationRuntime;

class ChatIntegration final : public BuiltIn {
public:
    static constexpr const char* kListModels = "list-models";

    explicit ChatIntegration(std::shared_ptr<const ChatProvider> provider) : provider_(std::move(provider)) {}

    static void addTo(IntegrationRuntime& runtime);

    void apply(bool) override {}
    juce::String status() const override;
    bool working() const override;
    bool check(StateDone done) const override;
    void run(const std::string& command, Session::Done done) override;

private:
    std::shared_ptr<const ChatProvider> provider_;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/integrations/Provider.h"
#include "core/integrations/Session.h"
#include "core/integrations/ToolOffers.h"

namespace hum::integrations {

inline constexpr const char* kServiceTarget = "service";
inline constexpr const char* kCheckTarget = "check";

class ToolProvider final : public Provider {
public:
    ToolProvider(ProviderInfo info, std::vector<ToolOfferSpec> offers, bool programFound);

    ProviderInfo info() const override { return info_; }
    bool provides(Service service, Want want) const override;
    StopAsk ask(const Ask& ask, AskProgress progress, AskDone done) const override;
    std::vector<std::string> hints(Service service) const override;
    void check(Service service, StateDone done) const override;

    static json::Value inputFor(const Ask& ask, const ToolOfferSpec& offer);
    static Answer answerFrom(const Outcome& o, Service service);
    static State stateFrom(const Outcome& o);

private:
    const ToolOfferSpec* offerFor(Service service) const;

    ProviderInfo info_;
    std::vector<ToolOfferSpec> offers_;
    bool programFound_ = false;
};

}

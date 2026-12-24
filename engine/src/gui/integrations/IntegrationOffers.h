// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/integrations/Offers.h"

namespace hum::integrations {

class IntegrationOffers : public juce::Component {
public:
    static constexpr const char* kListUrl = "https://humus.art/downloads/integrations/versions.json";
    static constexpr const char* kAccountPage = "https://humus.art/account/integrations";
    static constexpr int kWidth = 600;
    static constexpr int kHeight = 460;

    struct Answer {
        int status = 0;
        std::string body;
    };
    using Fetch = std::function<void(std::function<void(Answer)>)>;
    static Fetch& fetcher();

    explicit IntegrationOffers(std::map<std::string, std::string> installedVersions);
    ~IntegrationOffers() override;

    std::function<void(const juce::String& name, const std::string& markdown)> onReadMe;
    std::function<void()> onGetIt;

    void ask();
    void show(const Answer& answer);
    void setInstalled(std::map<std::string, std::string> installedVersions);

    int rowCount() const { return (int) rows_.size(); }
    juce::String messageForTest() const { return message_.getText(); }
    bool retryShownForTest() const { return retry_.isVisible(); }
    juce::String standingForTest(int row) const;
    void readMeForTest(int row);
    void getItForTest(int row);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    class Row;

    void rebuild();
    void tell(const juce::String& text, bool offerRetry);

    std::map<std::string, std::string> installed_;
    OffersReply reply_;
    bool answered_ = false;
    juce::Label intro_, message_;
    juce::TextButton retry_;
    juce::Viewport viewport_;
    juce::Component list_;
    std::vector<std::unique_ptr<Row>> rows_;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
};

}

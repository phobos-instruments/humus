// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationOffers.h"

#include <utility>

#include "gui/common/Localisation.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr int kMargin = 14;
constexpr int kIntroH = 52;
constexpr int kMessageH = 22;
constexpr int kRowH = 84;
constexpr int kButtonH = 26;
constexpr int kReadMeW = 92;
constexpr int kGetItW = 150;
constexpr int kRetryW = 96;
constexpr int kGap = 8;
constexpr int kConnectMs = 8000;
constexpr float kTitleFont = 14.0f;
constexpr float kSmallFont = 12.0f;

void fetchFromSite(std::function<void(IntegrationOffers::Answer)> done) {
    juce::Thread::launch([done = std::move(done)] {
        int status = 0;
        juce::String body;
        const auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                 .withConnectionTimeoutMs(kConnectMs)
                                 .withStatusCode(&status);
        if (auto in = juce::URL(IntegrationOffers::kListUrl).createInputStream(options)) body = in->readEntireStreamAsString();
        juce::MessageManager::callAsync([done, status, text = body.toStdString()] { done({status, text}); });
    });
}

juce::String standingLine(const Offer& offer, const std::string& installedVersion) {
    switch (standingOf(offer, installedVersion)) {
        case Standing::NotInstalled: return tr("integrations.offer-not-installed", "Not installed");
        case Standing::Installed: return tr("integrations.offer-installed", "Installed");
        case Standing::UpdateReady: break;
    }
    return tr("integrations.offer-update", "You have {installed}; {offered} is on humus.art",
              {{"installed", juce::String(installedVersion)}, {"offered", juce::String(offer.version)}});
}

}

class IntegrationOffers::Row : public juce::Component {
public:
    Row(const Offer& offer, const std::string& installedVersion) : offer_(offer) {
        title_.setText(juce::String(nameIn(offer)) + "  " + juce::String(offer.version),
                       juce::dontSendNotification);
        title_.setFont(juce::FontOptions(kTitleFont, juce::Font::bold));
        description_.setText(juce::String(descriptionIn(offer)), juce::dontSendNotification);
        description_.setFont(juce::FontOptions(kSmallFont));
        description_.setColour(juce::Label::textColourId, Palette::textDim);
        description_.setJustificationType(juce::Justification::topLeft);
        description_.setMinimumHorizontalScale(1.0f);
        standing_.setText(standingLine(offer, installedVersion), juce::dontSendNotification);
        standing_.setFont(juce::FontOptions(kSmallFont));
        standing_.setColour(juce::Label::textColourId,
                            standingOf(offer, installedVersion) == Standing::UpdateReady ? Palette::accent : Palette::textDim);
        readMe_.setButtonText(tr("integrations.info-read-me", "Read me"));
        getIt_.setButtonText(tr("integrations.offer-get", "Get it on humus.art"));
        for (auto* c : {(juce::Component*) &title_, (juce::Component*) &description_, (juce::Component*) &standing_,
                        (juce::Component*) &getIt_})
            addAndMakeVisible(c);
        if (!readMeIn(offer).empty()) addAndMakeVisible(readMe_);
    }

    juce::String standingText() const { return standing_.getText(); }
    const Offer& offer() const { return offer_; }
    juce::TextButton& readMeButton() { return readMe_; }
    juce::TextButton& getItButton() { return getIt_; }

    void paint(juce::Graphics& g) override {
        g.setColour(Palette::border);
        g.drawHorizontalLine(getHeight() - 1, 0.0f, (float) getWidth());
    }

    void resized() override {
        auto r = getLocalBounds().reduced(0, kGap);
        auto buttons = r.removeFromRight(kReadMeW + kGap + kGetItW).withSizeKeepingCentre(kReadMeW + kGap + kGetItW, kButtonH);
        getIt_.setBounds(buttons.removeFromRight(kGetItW));
        buttons.removeFromRight(kGap);
        readMe_.setBounds(buttons);
        r.removeFromRight(kGap);
        title_.setBounds(r.removeFromTop(20));
        standing_.setBounds(r.removeFromBottom(18));
        description_.setBounds(r);
    }

private:
    Offer offer_;
    juce::Label title_, description_, standing_;
    juce::TextButton readMe_, getIt_;
};

IntegrationOffers::Fetch& IntegrationOffers::fetcher() {
    static Fetch fetch = fetchFromSite;
    return fetch;
}

IntegrationOffers::IntegrationOffers(std::map<std::string, std::string> installedVersions)
    : installed_(std::move(installedVersions)) {
    intro_.setText(tr("integrations.offers-intro",
                      "These come from humus.art. Download one from your account there, then install it here with "
                      "Install from file..."),
                   juce::dontSendNotification);
    intro_.setJustificationType(juce::Justification::topLeft);
    intro_.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(intro_);
    message_.setColour(juce::Label::textColourId, Palette::textDim);
    message_.setFont(juce::FontOptions(kSmallFont));
    addAndMakeVisible(message_);
    retry_.setButtonText(tr("integrations.offers-retry", "Try again"));
    retry_.onClick = [this] { ask(); };
    addChildComponent(retry_);
    viewport_.setViewedComponent(&list_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);
    onGetIt = [] { juce::URL(kAccountPage).launchInDefaultBrowser(); };
    setSize(kWidth, kHeight);
}

IntegrationOffers::~IntegrationOffers() { *alive_ = false; }

void IntegrationOffers::ask() {
    rows_.clear();
    tell(tr("integrations.offers-asking", "Asking humus.art..."), false);
    resized();
    fetcher()([this, alive = alive_](Answer answer) {
        if (*alive) show(answer);
    });
}

void IntegrationOffers::show(const Answer& answer) {
    reply_ = readOffers(answer.status, answer.body);
    answered_ = true;
    rebuild();
}

void IntegrationOffers::setInstalled(std::map<std::string, std::string> installedVersions) {
    installed_ = std::move(installedVersions);
    if (answered_) rebuild();
}

void IntegrationOffers::rebuild() {
    rows_.clear();
    switch (reply_.answer) {
        case OffersAnswer::Listed: tell({}, false); break;
        case OffersAnswer::NoneYet: tell(tr("integrations.offers-none", "humus.art offers no integrations yet."), false); break;
        case OffersAnswer::Unreadable:
            tell(tr("integrations.offers-unreadable", "humus.art answered with a list Humus cannot read. Try again later."), true);
            break;
        case OffersAnswer::Unreachable:
            tell(tr("integrations.offers-unreachable", "Could not reach humus.art. Check your connection, then try again."), true);
            break;
    }
    for (const auto& offer : reply_.offers) {
        const auto found = installed_.find(offer.id);
        auto row = std::make_unique<Row>(offer, found == installed_.end() ? std::string() : found->second);
        row->readMeButton().onClick = [this, offer] {
            if (onReadMe) onReadMe(juce::String(nameIn(offer)), readMeIn(offer));
        };
        row->getItButton().onClick = [this] { if (onGetIt) onGetIt(); };
        list_.addAndMakeVisible(*row);
        rows_.push_back(std::move(row));
    }
    resized();
    repaint();
}

void IntegrationOffers::tell(const juce::String& text, bool offerRetry) {
    message_.setText(text, juce::dontSendNotification);
    retry_.setVisible(offerRetry);
}

juce::String IntegrationOffers::standingForTest(int row) const { return rows_.at((size_t) row)->standingText(); }

void IntegrationOffers::readMeForTest(int row) {
    auto& button = rows_.at((size_t) row)->readMeButton();
    if (button.isVisible() && button.onClick) button.onClick();
}

void IntegrationOffers::getItForTest(int row) {
    auto& button = rows_.at((size_t) row)->getItButton();
    if (button.onClick) button.onClick();
}

void IntegrationOffers::paint(juce::Graphics& g) { g.fillAll(Palette::background); }

void IntegrationOffers::resized() {
    auto r = getLocalBounds().reduced(kMargin);
    intro_.setBounds(r.removeFromTop(kIntroH));
    auto line = r.removeFromTop(kMessageH + kGap);
    if (retry_.isVisible()) retry_.setBounds(line.removeFromRight(kRetryW).withHeight(kMessageH + 4));
    message_.setBounds(line);
    viewport_.setBounds(r);
    const int width = r.getWidth() - viewport_.getScrollBarThickness();
    int y = 0;
    for (auto& row : rows_) {
        row->setBounds(0, y, width, kRowH);
        y += kRowH;
    }
    list_.setSize(width, y);
}

}

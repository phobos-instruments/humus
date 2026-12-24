// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/help/GuideBody.h"
#include "gui/integrations/IntegrationFactSheet.h"
#include "gui/integrations/IntegrationFacts.h"

namespace hum::integrations {

class IntegrationInfo : public juce::Component {
public:
    enum class Mode { Install, Info };
    static constexpr int kWidth = 560;
    static constexpr int kReadMeWidth = 640;
    static constexpr int kMostHeight = 600;

    IntegrationInfo(Mode mode, Summary summary);

    std::function<void()> onInstall;
    std::function<void()> onClose;
    std::function<void()> onRestore;
    std::function<void(const std::string& permission, bool allowed)> onPermission;
    const Summary& summary() const { return summary_; }
    void installForTest() { primary_.triggerClick(); }
    void closeForTest() { close_.triggerClick(); }
    bool offersInstallForTest() const { return primary_.isVisible(); }
    bool offersRestoreForTest() const { return restore_.isVisible(); }
    const GuideBody* readMeForTest() const { return readMe_.get(); }
    const juce::Component& factsForTest() const { return facts_; }
    juce::Button* permissionForTest(const std::string& permission) { return facts_.permissions().rowForTest(permission); }
    juce::Point<int> tickForTest(const std::string& permission) { return getLocalPoint(&facts_.permissions(), facts_.permissions().tickForTest(permission)); }
    juce::Viewport& viewportForTest() { return viewport_; }
    void restoreForTest() { restore_.triggerClick(); }
    juce::String installWordsForTest() const { return primary_.getButtonText(); }
    juce::String closeWordsForTest() const { return close_.getButtonText(); }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct Sheet : juce::Component {
        void paint(juce::Graphics& g) override;
        juce::Rectangle<int> divider;
    };

    int layOutSheet(int width);
    int footerHeight() const;

    Mode mode_;
    Summary summary_;
    IntegrationFactSheet facts_;
    std::unique_ptr<GuideBody> readMe_;
    Sheet sheet_;
    juce::Viewport viewport_;
    juce::TextButton showFiles_, copy_, primary_, close_, restore_;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/integrations/Services.h"
#include "gui/integrations/IntegrationRow.h"
#include "gui/integrations/ServiceAnswers.h"

namespace hum {
class FreeWindow;
}

namespace hum::integrations {

class CommandCalls;
class IntegrationInfo;
class IntegrationOffers;
class IntegrationPackage;

class IntegrationsView : public juce::Component, private juce::ChangeListener {
public:
    explicit IntegrationsView(CommandCalls* calls = nullptr);
    ~IntegrationsView() override;

    void refresh();
    void installFile(const juce::File& zip);
    void showInfo(const std::string& id);
    void restore(const std::string& id);
    void showReadMe(const juce::String& name, const std::string& markdown);
    void showOffers();
    IntegrationOffers* offersForTest() const;
    IntegrationInfo* confirmationForTest() const;
    IntegrationInfo* infoForTest(const std::string& id) const;
    juce::Component* readMeForTest() const;
    const juce::String& removeQuestionForTest() const { return removeQuestion_; }
    int rowCount() const { return (int) rows_.size(); }
    const IntegrationRow* rowForTest(int i) const { return rows_.at((size_t) i).get(); }
    IntegrationRow* rowForTest(int i) { return rows_.at((size_t) i).get(); }
    juce::String statusForTest() const { return status_.getText(); }
    bool offersWaysToAddForTest() const { return offersBtn_.isVisible() && installBtn_.isVisible(); }
    int answerChoicesForTest(Service service) const;
    ServiceAnswers& answersForTest() { return answers_; }

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

private:

    void changeListenerCallback(juce::ChangeBroadcaster*) override { refresh(); }
    void askToRemove(const std::string& id);
    void remove(const std::string& id);
    void chooseAndInstall();
    void confirmInstall();
    void closeConfirmation();
    void say(const juce::String& text);
    static std::map<std::string, std::string> installedVersions();

    CommandCalls* calls_;
    std::shared_ptr<juce::ChangeBroadcaster> news_;
    juce::Label title_, intro_, status_;
    juce::Viewport viewport_;
    juce::Component list_;
    std::vector<std::unique_ptr<IntegrationRow>> rows_;
    ServiceAnswers answers_{{Service::Get, Service::Hear}};
    juce::TextButton installBtn_, folderBtn_, offersBtn_;
    std::unique_ptr<juce::FileChooser> chooser_;
    std::unique_ptr<IntegrationPackage> package_;
    std::unique_ptr<FreeWindow> confirmation_;
    std::map<std::string, std::unique_ptr<FreeWindow>> infos_;
    std::unique_ptr<FreeWindow> readMe_;
    std::unique_ptr<FreeWindow> offers_;
    juce::String removeQuestion_;
};

}

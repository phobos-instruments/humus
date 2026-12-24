// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/integrations/Ask.h"
#include "core/integrations/Services.h"

namespace hum::integrations {

class ServiceAnswers : public juce::Component {
public:
    explicit ServiceAnswers(std::vector<Service> services) : services_(std::move(services)) {}

    void rebuild();
    int preferredHeight() const;
    int choicesForTest(Service service) const;
    juce::String stateForTest(Service service) const;
    juce::Button* testButtonForTest(Service service);
    void resized() override;
    void visibilityChanged() override { checkUnseen(); }
    void parentHierarchyChanged() override { checkUnseen(); }

    std::function<void()> onChosen;

private:
    struct Row {
        Service service = Service::Get;
        juce::Label label, state;
        juce::ComboBox choice;
        juce::TextButton test;
        std::vector<std::string> ids;
        std::string active;
    };
    Row* rowFor(Service service) const;
    void check(Row& row);
    void checkUnseen();
    void arrived(Service service, const std::string& id, const State& state);
    void show(Row& row, const State& state);
    void showChecking(Row& row);

    const std::vector<Service> services_;
    std::vector<std::unique_ptr<Row>> rows_;
    std::map<Service, std::pair<std::string, State>> checked_;
    std::map<Service, std::string> checking_;
};

}

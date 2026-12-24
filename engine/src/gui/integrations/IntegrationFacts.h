// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "gui/integrations/IntegrationTrust.h"
#include "gui/integrations/IntegrationsStore.h"

namespace hum::integrations {

class IntegrationPackage;

struct Fact {
    juce::String label;
    juce::String value;
    bool mono = false;
};

struct PermissionAsked {
    std::string name;
    juce::String title;
    juce::String words;
    bool allowed = true;
    bool isNew = false;
};

struct Summary {
    juce::String name;
    juce::String warning;
    bool runsAProgram = false;
    std::vector<Fact> about;
    std::vector<PermissionAsked> permissions;
    std::vector<Fact> facts;
    juce::File folder;
    std::string readMe;
    juce::String fingerprint;
    Kept kept = Kept::Original;
    bool canRestore = false;
    bool replacesChanges = false;
};

juce::String permissionTitle(const std::string& permission);
juce::String permissionInWords(const std::string& permission);
juce::String asksNothing();
juce::String groupedFingerprint(const std::string& hex);
juce::String fileList(const std::vector<std::string>& files);
juce::String keptTag(Kept kept);
Summary summaryForInstall(const IntegrationPackage& package);
Summary summaryForInfo(const Installed& installed);
juce::String summaryText(const Summary& summary);

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "gui/integrations/IntegrationsStore.h"

namespace hum::integrations {

class IntegrationPackage {
public:
    explicit IntegrationPackage(const juce::File& zip);
    ~IntegrationPackage();
    IntegrationPackage(const IntegrationPackage&) = delete;
    IntegrationPackage& operator=(const IntegrationPackage&) = delete;

    bool ok() const { return error_.empty(); }
    const std::string& error() const { return error_; }
    const Installed& contents() const { return contents_; }
    const std::string& fingerprint() const { return fingerprint_; }
    const std::vector<std::string>& files() const { return files_; }
    const juce::File& source() const { return source_; }
    const std::string& replacing() const { return replacing_; }
    bool asksAnew(const std::string& permission) const;
    bool replacesChanges() const { return replacesChanges_; }
    const std::vector<std::string>& changed() const { return changed_; }
    bool install(std::string& id, std::string& error);

private:
    void open();
    bool unpack(juce::ZipFile& zip);
    juce::File rootIn() const;
    void leaveOutWhatInstallSkips(const juce::File& root) const;

    juce::File source_, staging_;
    Installed contents_;
    std::string fingerprint_, replacing_, error_;
    std::vector<std::string> files_, changed_;
    std::vector<std::string> askedBefore_;
    bool replacesChanges_ = false;
};

}

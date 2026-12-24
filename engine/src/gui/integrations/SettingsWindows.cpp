// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/SettingsWindows.h"

#include <utility>

#include "gui/app/FreeWindow.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/IntegrationRuntime.h"
#include "gui/integrations/IntegrationsStore.h"
#include "gui/integrations/SettingsForm.h"

namespace hum::integrations {

SettingsWindows::SettingsWindows(IntegrationRuntime& runtime) : runtime_(runtime) {}

SettingsWindows::~SettingsWindows() = default;

void SettingsWindows::open(const std::string& id, const juce::String& reason) {
    if (const auto it = windows_.find(id); it != windows_.end()) {
        if (auto* form = dynamic_cast<SettingsForm*>(it->second->getContentComponent())) form->setReason(reason);
        clickableAboveAnyModal(*it->second);
        it->second->toFront(true);
        return;
    }
    Installed installed;
    if (!IntegrationsStore::installed(id, installed)) return;
    const auto title = tr("settings.window-title", "{integration} settings", {{"integration", juce::String(installed.manifest.name)}});
    auto* form = new SettingsForm(std::move(installed), &runtime_);
    form->setReason(reason);
    form->onSaved = [this, id](const std::string& key) { saved(id, key); };
    form->onAsked = [this] { news_->sendChangeMessage(); };
    auto window = std::make_unique<FreeWindow>(title, form);
    window->onClose = [this, id] {
        const auto closing = id;
        windows_.erase(closing);
    };
    clickableAboveAnyModal(*window);
    windows_[id] = std::move(window);
}

void SettingsWindows::close(const std::string& id) { windows_.erase(id); }

SettingsForm* SettingsWindows::formFor(const std::string& id) const {
    const auto it = windows_.find(id);
    return it == windows_.end() ? nullptr : dynamic_cast<SettingsForm*>(it->second->getContentComponent());
}

void SettingsWindows::saved(const std::string& id, const std::string& key) {
    IntegrationsStore::load();
    Installed installed;
    if (IntegrationsStore::installed(id, installed) && key == installed.manifest.runtime.program) runtime_.stop(id);
    else runtime_.settingsChanged(id);
    if (auto* form = formFor(id)) form->reread();
    news_->sendChangeMessage();
}

}

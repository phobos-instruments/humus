// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationRow.h"

#include <initializer_list>
#include <utility>

#include "core/app/AppPaths.h"
#include "core/integrations/IntegrationFiles.h"
#include "core/integrations/Recipe.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/IntegrationFacts.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationTrust.h"
#include "gui/integrations/ReadinessText.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr int kIconW = 26;

}

IntegrationRow::IntegrationRow(Installed installed, const std::vector<std::string>& folders)
    : ListCard(installed.manifest.id.empty() ? pathOf(fileAt(installed.folder)) : installed.manifest.id),
      installed_(std::move(installed)),
      remove_(IconGlyph::Trash, tr("integrations.uninstall-tip", "Uninstall")),
      settings_(IconGlyph::Gear, tr("integrations.settings-tip", "Settings")),
      info_(IconGlyph::Info, tr("integrations.info-tip", "Who made it, what it runs, what it may do in Humus, and its fingerprint.")),
      copy_(tr("integrations.copy-address", "Copy address")) {
    const bool usable = installed_.usable();
    const auto shownName = usable ? juce::String(installed_.manifest.name) : fileAt(installed_.folder).getFileName();
    setHeading(shownName, !usable ? juce::String() : installed_.builtIn ? tr("integrations.built-in-tag", "built in") : versionTag());
    setAbout(juce::String(installed_.manifest.description));
    auto& enable = power();
    enable.setTooltip(tr("integrations.switch-tip", "Switch it on or off"));
    enable.setToggleState(usable && IntegrationSettings::isOn(installed_.manifest.id), juce::dontSendNotification);
    enable.setEnabled(usable);
    enable.onClick = [this] {
        bool on = power().getToggleState();
        if (on && !IntegrationTrust::switchingOn(installed_).empty()) on = false;
        IntegrationSettings::setOn(installed_.manifest.id, on);
        if (onSwitched) onSwitched(installed_.manifest.id, on);
        if (onChanged) onChanged();
    };
    remove_.onClick = [this] {
        if (onRemove) onRemove(installed_.usable() ? installed_.manifest.id : fileAt(installed_.folder).getFileName().toStdString());
    };
    copy_.setTooltip(tr("integrations.copy-address-tip", "Copies the address to give a program that connects to it."));
    copy_.onClick = [this] {
        if (handler_ != nullptr) juce::SystemClipboard::copyTextToClipboard(handler_->address());
    };
    settings_.onClick = [this] {
        if (openSettings_) openSettings_(installed_.manifest.id);
    };
    info_.onClick = [this] {
        if (onInfo) onInfo(installed_.manifest.id);
    };
    for (juce::Component* action : std::initializer_list<juce::Component*>{&settings_, &info_, &remove_, &copy_}) addChildComponent(*action);
    remove_.setVisible(!installed_.builtIn);
    info_.setVisible(usable);
    addAction(settings_, kIconW);
    addAction(info_, kIconW);
    addAction(remove_, kIconW);
    addAction(copy_, copy_.bestWidth());
    ready_ = usable && !installed_.builtIn;
    if (installed_.builtIn) enable.setEnabled(false);
    const auto status = !usable ? tr("integrations.broken", "Cannot be used: {reason}", {{"reason", juce::String(installed_.error)}})
                        : installed_.builtIn ? tr("integrations.app-only", "Only the Humus app runs it")
                                             : readiness(folders);
    const auto held = usable && !installed_.builtIn ? heldStatus() : juce::String();
    if (held.isNotEmpty()) ready_ = false;
    setState(held.isNotEmpty() ? held : status, held.isNotEmpty() || !usable ? Tone::Warn : installed_.builtIn ? Tone::Quiet : readyTone());
}

juce::String IntegrationRow::readiness(const std::vector<std::string>& folders) {
    const auto& m = installed_.manifest;
    const auto stored = IntegrationsStore::readerFor(m);
    for (const auto& s : m.settings)
        if (s.type == kProgramType && settingShown(s, m.settings, stored) && !runnableProgram(IntegrationsStore::programFor(m, s, folders).path)) {
            ready_ = false;
            return tr("integrations.choose-program", "Choose where {program} is", {{"program", juce::String(s.title)}});
        }
    if (const auto missing = missingSettings(m, stored); !missing.empty()) {
        ready_ = false;
        return tr("integrations.fill-in", "Fill in {setting} in its settings", {{"setting", juce::String(missing.front()->title)}});
    }
    return tr("integrations.ready", "Ready");
}

juce::String IntegrationRow::versionTag() const {
    const juce::String version(installed_.manifest.version);
    const auto state = keptTag(IntegrationTrust::kept(installed_));
    return state.isEmpty() ? tr("integrations.version", "v{version}", {{"version", version}})
                           : tr("integrations.version-tagged", "v{version}, {state}", {{"version", version}, {"state", state}});
}

juce::String IntegrationRow::heldStatus() const {
    if (IntegrationSettings::isOn(installed_.manifest.id)) return {};
    switch (IntegrationTrust::record(installed_.manifest.id).held) {
        case Held::Changed:
            return tr("integrations.held-changed", "Switched off: its code changed outside Humus. Switch it on to accept the change.");
        case Held::Opaque: {
            const auto opaque = opaqueFiles(installed_.folder);
            if (opaque.empty()) return {};
            return tr("integrations.held-opaque", "Switched off: {file} is code Humus cannot show you",
                      {{"file", juce::String(opaque.front().path)}});
        }
        case Held::No: break;
    }
    return {};
}

IntegrationRow::Tone IntegrationRow::readyTone() const {
    if (!power().getToggleState()) return Tone::Quiet;
    return ready_ ? Tone::Good : Tone::Warn;
}

void IntegrationRow::offerSettings(std::function<void(const std::string& id)> open) {
    openSettings_ = std::move(open);
    const auto& m = installed_.manifest;
    settings_.setVisible(installed_.usable() && openSettings_ != nullptr && (!m.settings.empty() || !m.contributes.buttons.empty()));
    resized();
}

void IntegrationRow::runBy(BuiltIn* handler, Ask ask) {
    if (!installed_.builtIn || !installed_.usable() || handler == nullptr) return;
    handler_ = handler;
    power().setEnabled(true);
    ready_ = handler->working() || !power().getToggleState();
    show(handler->status(), handler->working() ? Tone::Good : power().getToggleState() ? Tone::Warn : Tone::Quiet);
    if (ask == Ask::Now && handler->check([safe = SafePointer<IntegrationRow>(this)](State state) {
            juce::MessageManager::callAsync([safe, state = std::move(state)] { if (safe != nullptr) safe->arrived(state); });
        }))
        show(tr("integrations.state-checking", "Checking..."), Tone::Quiet);
    copy_.setVisible(handler->address().isNotEmpty());
    resized();
}

void IntegrationRow::arrived(const State& state) {
    ready_ = state.readiness == Readiness::Ready;
    show(stateInWords(state), ready_ ? Tone::Good : Tone::Warn);
}

void IntegrationRow::show(const juce::String& status, Tone tone) {
    setState(status, tone);
    if (onStatus) onStatus();
}

}

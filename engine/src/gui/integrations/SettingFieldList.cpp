// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/SettingFieldList.h"

#include <set>
#include <utility>

#include "core/app/AppPaths.h"
#include "core/integrations/Recipe.h"
#include "core/integrations/SettingPaths.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/FieldWords.h"
#include "gui/sheet/FoldHeader.h"
#include "gui/integrations/IntegrationRuntime.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/ModelWords.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr int kLongestNote = 300;

juce::String problemText(const SettingSpec& s, SettingFault fault) {
    const auto field = juce::String(s.title);
    switch (fault) {
        case SettingFault::Needed: return tr("settings.needed", "{field} is needed", {{"field", field}});
        case SettingFault::NotANumber: return tr("settings.not-a-number", "{field} must be a number", {{"field", field}});
        case SettingFault::OutOfRange:
            return tr("settings.out-of-range", "{field} must be {range}",
                      {{"field", field},
                       {"range", rangeText(s.minimum.isNumber(), s.minimum.number(), s.maximum.isNumber(), s.maximum.number())}});
        case SettingFault::NotALink:
            return tr("settings.not-a-link", "{field} must start with http:// or https://", {{"field", field}});
        case SettingFault::NotAnOption: return tr("settings.not-an-option", "{field} must be one of its choices", {{"field", field}});
        case SettingFault::None: break;
    }
    return {};
}

juce::String pathProblem(const SettingSpec& s, const std::string& path) {
    const juce::String at(path);
    switch (path.empty() ? PathFault::None : pathFault(s, path)) {
        case PathFault::NothingThere: return tr("settings.nothing-at", "There is nothing at {path}", {{"path", at}});
        case PathFault::NoSuchProgram: return tr("settings.no-program-called", "No program called {name} was found", {{"name", at}});
        case PathFault::WrongKind:
            return s.type == kProgramType  ? tr("settings.not-a-program", "{path} is not a program", {{"path", at}})
                   : s.type == kFolderType ? tr("settings.not-a-folder", "{path} is not a folder", {{"path", at}})
                                           : tr("settings.not-a-file", "{path} is not a file", {{"path", at}});
        case PathFault::None: break;
    }
    return {};
}

bool missingPath(const SettingSpec& s, const std::string& stored) {
    if (s.type == kProgramType) return !runnableProgram(stored);
    return isPathType(s.type) && !stored.empty() && pathFault(s, stored) != PathFault::None;
}

bool listsMayDependOn(const SettingSpec& s) { return s.type == kUrlType || s.type == kSecretType || isPathType(s.type); }

}

std::vector<std::string> SettingFieldList::everyKeyOf(const Manifest& manifest) {
    std::vector<std::string> keys;
    for (const auto& s : manifest.settings) keys.push_back(s.key);
    return keys;
}

SettingFieldList::SettingFieldList(const Manifest& manifest, const std::vector<std::string>& keys, IntegrationRuntime* runtime, Shape shape)
    : manifest_(manifest), stored_(IntegrationsStore::readerFor(manifest)), calls_(manifest.id, runtime), runtime_(runtime), shape_(shape) {
    for (const auto& key : keys) {
        const auto* s = manifest_.setting(key);
        if (s == nullptr) continue;
        auto f = std::make_unique<SettingField>(*s, stored_(*s));
        f->onCommit = [this, raw = f.get()](const std::string& text) { save(*raw, text); };
        f->onAsk = [this, raw = f.get()] { ask(raw->spec().asks(), raw->spec().key); };
        f->letAsk(calls_.canRun());
        f->setAsking(false);
        if (f->isShelf() && runtime_ != nullptr) followDownloads(*f);
        addAndMakeVisible(*f);
        fields_.push_back(std::move(f));
    }
    for (const auto& f : fields_)
        if (!f->spec().optionsFrom.empty()) f->setOptions(IntegrationSettings::cachedOptions(integration(), f->spec().key));
    fold_ = std::make_unique<FoldHeader>(tr("settings.programs", "Programs"));
    fold_->onClick = [this] {
        fold_->show(!fold_->open(), fold_->wordsForTest(), needsPrograms());
        refresh();
    };
    addChildComponent(*fold_);
    askForOptions();
    refresh();
}

SettingFieldList::~SettingFieldList() {
    if (news_ != nullptr) news_->removeChangeListener(this);
}

void SettingFieldList::followDownloads(SettingField& f) {
    auto& downloads = runtime_->downloads();
    if (news_ == nullptr) {
        news_ = downloads.news();
        news_->addChangeListener(this);
        finished_ = downloads.finished();
    }
    f.shelf()->setFind([this, key = f.spec().key](const std::string& option) { return runtime_->downloads().find(integration(), key, option); });
    f.onDownload = [this, raw = &f](const std::string& option) {
        answer_ = {};
        pressed_ = false;
        runtime_->downloads().start(integration(), raw->spec().key, raw->spec().download, option);
    };
    f.onStop = [this, key = f.spec().key](const std::string& option) { runtime_->downloads().stop(integration(), key, option); };
}

void SettingFieldList::changeListenerCallback(juce::ChangeBroadcaster*) {
    const int finished = runtime_->downloads().finished();
    if (std::exchange(finished_, finished) != finished) {
        for (const auto& f : fields_)
            if (f->isShelf()) f->setOptions(IntegrationSettings::cachedOptions(integration(), f->spec().key));
        askForOptions();
    }
    for (const auto& f : fields_)
        if (f->isShelf()) f->shelf()->refresh();
    if (onChanged) onChanged();
}

juce::String SettingFieldList::failedDownload() const {
    for (const auto& f : fields_) {
        if (!f->isShelf() || !f->isVisible() || runtime_ == nullptr) continue;
        for (const auto& option : f->optionValues())
            if (const auto* d = runtime_->downloads().find(integration(), f->spec().key, option); d != nullptr && !d->problem.empty())
                return failedWords(option, d->problem);
    }
    return {};
}

SettingField* SettingFieldList::field(const std::string& key) const {
    for (const auto& f : fields_)
        if (f->spec().key == key) return f.get();
    return nullptr;
}

bool SettingFieldList::alreadySo(const SettingSpec& s, const std::string& path) const {
    return path.empty() ? IntegrationSettings::value(integration(), s.key).empty() : path == stored_(s);
}

void SettingFieldList::save(SettingField& f, const std::string& typed) {
    const auto& s = f.spec();
    const bool path = isPathType(s.type);
    const auto text = path ? typedPath(s, typed, pathOf(juce::File::getSpecialLocation(juce::File::userHomeDirectory)),
                                       IntegrationsStore::programFolders())
                           : typed;
    const auto fault = settingFault(s, text);
    const auto problem = path ? pathProblem(s, text) : fault == SettingFault::Needed ? juce::String() : problemText(s, fault);
    f.setProblem(problem);
    if (problem.isNotEmpty()) return refresh();
    if (path && alreadySo(s, text)) {
        f.setStored(stored_(s));
        return refresh();
    }
    answer_ = {};
    pressed_ = false;
    if (s.type == kSecretType) {
        if (!IntegrationsStore::keepSecret(integration(), s.key, text))
            f.setProblem(tr("settings.secret-not-kept", "The system's password store did not keep it"));
    } else {
        IntegrationSettings::setValue(integration(), s.key, text);
    }
    f.setStored(stored_(s));
    refresh();
    if (onSaved) onSaved(s.key);
    if (listsMayDependOn(s)) askForOptions();
}

void SettingFieldList::reread() {
    for (const auto& f : fields_) {
        const auto now = stored_(f->spec());
        if (now == f->stored()) continue;
        f->setStored(now);
        answer_ = {};
        pressed_ = false;
    }
    refresh();
}

void SettingFieldList::refresh() {
    for (const auto& f : fields_) {
        const auto& s = f->spec();
        f->setVisible(settingShown(s, manifest_.settings, stored_));
        const auto stored = stored_(s);
        if (s.type == kProgramType && stored != f->stored()) f->setStored(stored);
        if (missingPath(s, stored))
            f->setNeed(settingRequired(manifest_, s) || !stored.empty()
                           ? tr("settings.program-not-found", "{field} was not found", {{"field", juce::String(s.title)}})
                           : juce::String());
        else
            f->setNeed(settingRequired(manifest_, s) && settingText(s, stored).empty() ? problemText(s, SettingFault::Needed)
                                                                                       : juce::String());
    }
    showFold();
    resized();
    repaint();
    if (onChanged) onChanged();
}

void SettingFieldList::say(const juce::String& answer, bool warns) {
    answer_ = {answer, warns};
    pressed_ = true;
    refresh();
}

SettingStatus SettingFieldList::status() const {
    const auto first = [this](const juce::String& (SettingField::*said)() const) {
        for (const auto& f : fields_)
            if (f->isVisible() && (f.get()->*said)().isNotEmpty()) return (f.get()->*said)();
        return juce::String();
    };
    if (const auto problem = first(&SettingField::problem); problem.isNotEmpty()) return {problem, true};
    if (const auto failed = failedDownload(); failed.isNotEmpty()) return {failed, true};
    if (pressed_ && answer_.text.isNotEmpty()) return answer_;
    if (const auto need = first(&SettingField::need); need.isNotEmpty()) return {need, true};
    return answer_;
}

void SettingFieldList::showStatusOn(juce::Label& line) const {
    const auto now = status();
    line.setText(now.text, juce::dontSendNotification);
    line.setTooltip(now.text);
    line.setColour(juce::Label::textColourId, now.warns ? Palette::warnAmber() : Palette::textDim);
}

void SettingFieldList::askForOptions() {
    std::set<std::string> commands;
    for (const auto& f : fields_)
        if (!f->spec().optionsFrom.empty()) commands.insert(f->spec().optionsFrom);
    for (const auto& command : commands) ask(command, {});
}

void SettingFieldList::ask(const std::string& command, const std::string& asker) {
    if (!calls_.canRun()) return;
    const int turn = ++turns_[command];
    for (const auto& f : fields_)
        if (f->spec().asks() == command) f->setAsking(f->isShelf() || f->spec().key == asker);
    answer_ = {asker.empty() ? juce::String() : tr("settings.asking", "Asking..."), false};
    pressed_ = !asker.empty();
    refresh();
    calls_.run(command, [this, command, asker, turn](const Outcome& o) {
        if (turns_[command] == turn) answered(command, asker, o);
    });
}

void SettingFieldList::answered(const std::string& command, const std::string& asker, const Outcome& o) {
    const auto options = o.ok ? optionsFromAnswer(o.structured, o.text) : std::vector<Option>{};
    const auto failure = o.ok ? juce::String() : tr("settings.not-reachable", "Not reachable: {reason}", {{"reason", juce::String(o.error)}});
    bool listed = false;
    answers_ = o.ok;
    for (const auto& f : fields_) {
        const auto& s = f->spec();
        if (s.asks() == command) f->setAsking(false);
        if (s.optionsFrom != command) continue;
        listed = true;
        if (!o.ok) continue;
        IntegrationSettings::cacheOptions(integration(), s.key, options);
        f->setOptions(options);
        f->setFree(o.structured["free"].number());
    }
    const auto said = juce::String(o.text).trim();
    const auto note = o.ok ? juce::String(o.structured["note"].text()).trim().substring(0, kLongestNote) : juce::String();
    if (!o.ok && (!asker.empty() || !pressed_)) answer_ = {failure, true};
    else if (!asker.empty() && listed) answer_ = {(listedBy(command, (int) options.size()) + "\n" + note).trim(), options.empty()};
    else if (!asker.empty()) answer_ = {said.isEmpty() ? tr("settings.answering", "Answering") : said, false};
    else if (!pressed_) answer_ = {note, false};
    if (!asker.empty()) pressed_ = true;
    refresh();
    if (!asker.empty() && onAsked) onAsked();
}

juce::String SettingFieldList::listedBy(const std::string& command, int count) const {
    for (const auto& f : fields_)
        if (f->spec().optionsFrom == command)
            return trn("settings.listed", "Answering: {n} choice for {field}", "Answering: {n} choices for {field}", count,
                       {{"field", juce::String(f->spec().title)}});
    return {};
}

bool SettingFieldList::shownForTest(const std::string& key) const {
    const auto* f = field(key);
    return f != nullptr && settingShown(f->spec(), manifest_.settings, stored_);
}

void SettingFieldList::commitForTest(const std::string& key, const std::string& text) {
    if (auto* f = field(key)) f->commitForTest(text);
}

void SettingFieldList::typeForTest(const std::string& key, const std::string& text) {
    if (auto* f = field(key)) f->typeForTest(text);
}

juce::TextButton* SettingFieldList::sideForTest(const std::string& key) const {
    const auto* f = field(key);
    return f != nullptr ? f->sideForTest() : nullptr;
}

bool SettingFieldList::markedForTest(const std::string& key) const {
    const auto* f = field(key);
    return f != nullptr && f->markedForTest();
}

juce::String SettingFieldList::textForTest(const std::string& key) const {
    const auto* f = field(key);
    return f != nullptr ? f->textForTest() : juce::String();
}

std::string SettingFieldList::storedForTest(const std::string& key) const {
    const auto* f = field(key);
    return f != nullptr ? f->stored() : std::string();
}

juce::StringArray SettingFieldList::optionsShownForTest(const std::string& key) const {
    const auto* f = field(key);
    return f != nullptr ? f->optionsShownForTest() : juce::StringArray();
}

std::vector<std::string> SettingFieldList::optionsForTest(const std::string& key) const {
    const auto* f = field(key);
    return f != nullptr ? f->optionValues() : std::vector<std::string>{};
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationFacts.h"

#include <algorithm>
#include <cstddef>
#include <set>

#include "core/app/AppPaths.h"
#include "core/app/GuideFlow.h"
#include "core/integrations/IntegrationFiles.h"
#include "core/integrations/ReadMe.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/IntegrationEdits.h"
#include "gui/integrations/IntegrationPackage.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationTrust.h"

namespace hum::integrations {

namespace {

constexpr int kFingerprintGroup = 16;
constexpr std::size_t kFilesNamed = 4;

juce::String programTitle(const Manifest& m, const std::string& key) {
    const auto* s = m.setting(key);
    return juce::String(s != nullptr && !s->title.empty() ? s->title : key);
}

juce::String commandLine(const Manifest& m, const std::string& program, const std::vector<std::string>& args) {
    auto line = programTitle(m, program);
    const auto slot = std::string(kIntegrationSlot) + "/";
    for (const auto& a : args) line << " " << juce::String(a.rfind(slot, 0) == 0 ? a.substr(slot.size()) : a);
    return line;
}

juce::StringArray programsOf(const Manifest& m) {
    juce::StringArray out;
    if (m.runtime.kind == kProcessRuntime) out.addIfNotAlreadyThere(programTitle(m, m.runtime.program));
    for (const auto& o : m.offers) out.addIfNotAlreadyThere(programTitle(m, o.program));
    return out;
}

juce::String runsLines(const Manifest& m) {
    juce::StringArray lines;
    if (m.runtime.kind == kProcessRuntime) lines.add(commandLine(m, m.runtime.program, m.runtime.args));
    for (const auto& o : m.offers) lines.addIfNotAlreadyThere(commandLine(m, o.program, o.args));
    return lines.joinIntoString("\n");
}

std::vector<PermissionAsked> permissionsOf(const Manifest& m) {
    std::vector<PermissionAsked> out;
    for (const auto& p : m.permissions) out.push_back({p, permissionTitle(p), permissionInWords(p), IntegrationSettings::grants(m.id, p)});
    return out;
}

juce::String pageInWords(const std::string& page) {
    if (page == kAudioPage) return tr("settings-category.audio", "Audio");
    if (page == kGraphicsPage) return tr("settings-category.graphics", "Graphics & UI");
    if (page == kMidiPage) return tr("settings-category.midi", "MIDI & OSC");
    return tr("settings-category.video", "Video");
}

juce::String sectionLines(const Manifest& m) {
    juce::StringArray lines;
    for (const auto& s : m.contributes.sections)
        lines.add(tr("integrations.info-section", "{section}, on {page}", {{"section", juce::String(s.title)}, {"page", pageInWords(s.page)}}));
    return lines.joinIntoString("\n");
}

juce::String filesLine(const std::string& folder) {
    juce::int64 bytes = 0;
    const auto files = filesOf(folder, Counting::AsInstalled);
    for (const auto& f : files) bytes += fileAt(folder).getChildFile(juce::String(f)).getSize();
    return trn("integrations.info-files", "{n} file, {size}", "{n} files, {size}", (int) files.size(),
               {{"size", juce::File::descriptionOfSizeInBytes(bytes)}});
}

std::vector<std::string> codeOnly(std::vector<std::string> files) {
    files.erase(std::remove_if(files.begin(), files.end(), [](const std::string& f) { return !isCode(f); }), files.end());
    return files;
}

juce::String changesLine(const Installed& installed, Kept kept) {
    const auto changed = IntegrationEdits::changed(installed);
    const auto files = fileList(kept == Kept::ChangedOutside ? codeOnly(changed) : changed);
    switch (kept) {
        case Kept::ModifiedByYou:
            return files.isEmpty() ? tr("integrations.info-changed-by-you", "Changed by you since it was installed")
                                   : tr("integrations.info-changed-files", "Changed by you: {files}", {{"files", files}});
        case Kept::ChangedOutside:
            return tr("integrations.info-code-changed",
                      "Its code changed outside Humus{files}. It stays off until you switch it on, which accepts the change.",
                      {{"files", files.isEmpty() ? juce::String() : ": " + files}});
        case Kept::Original: break;
    }
    return tr("integrations.info-as-installed", "As it was installed");
}

std::string readMeFor(const Installed& installed) {
    return installed.builtIn ? embeddedPage(kBuiltInReadMePrefix + installed.manifest.id).text : readMeText(installed.folder);
}

Summary common(const Installed& installed) {
    const auto& m = installed.manifest;
    Summary s;
    s.name = juce::String(m.name);
    s.folder = fileAt(installed.folder);
    s.readMe = readMeFor(installed);
    s.permissions = permissionsOf(m);
    if (installed.builtIn) {
        s.warning = tr("integrations.info-built-in", "Built into Humus. It runs inside the app and nothing else is installed.");
    } else if (const auto programs = programsOf(m); !programs.isEmpty()) {
        s.runsAProgram = true;
        s.warning = tr("integrations.info-warning",
                       "When you use it, it runs {program} on your computer, with your access to your files. Humus does "
                       "not check what a program does: install it only if you trust where it comes from.",
                       {{"program", programs.joinIntoString(", ")}});
    }
    s.about.push_back({tr("integrations.info-author", "Author"),
                       m.author.empty() ? tr("integrations.info-no-author", "Not given") : juce::String(m.author)});
    if (!m.homepage.empty()) s.about.push_back({tr("integrations.info-homepage", "Homepage"), juce::String(m.homepage)});
    if (const auto runs = runsLines(m); runs.isNotEmpty()) s.facts.push_back({tr("integrations.info-runs", "Runs"), runs, true});
    if (const auto added = sectionLines(m); added.isNotEmpty()) s.facts.push_back({tr("integrations.info-sections", "Adds to Settings"), added});
    return s;
}

}

juce::String permissionTitle(const std::string& permission) {
    if (permission == "read") return tr("integrations.permission-read", "Read");
    if (permission == "listen") return tr("integrations.permission-listen", "Listen");
    if (permission == "files") return tr("integrations.permission-files", "Files");
    if (permission == "edit") return tr("integrations.permission-edit", "Edit");
    if (permission == "transport") return tr("integrations.permission-transport", "Transport");
    if (permission == "network") return tr("integrations.permission-network", "Network");
    if (permission == "commands") return tr("integrations.permission-commands", "Commands");
    if (permission == "save") return tr("integrations.permission-save", "Save");
    return juce::String(permission);
}

juce::String permissionInWords(const std::string& permission) {
    if (permission == "read") return tr("integrations.may-read", "The patch and the song");
    if (permission == "listen") return tr("integrations.may-listen", "Hear what plays, and render the song to measure it");
    if (permission == "files") return tr("integrations.may-files", "Find and read files in the folders you share with Humus, and ask you to share another");
    if (permission == "edit") return tr("integrations.may-edit", "Change the patch and the song, each change one undo step");
    if (permission == "transport") return tr("integrations.may-transport", "Start and stop playback");
    if (permission == "network") return tr("integrations.may-network", "Fetch from the web through another integration");
    if (permission == "commands") return tr("integrations.may-commands", "Run the commands of other integrations you switched on");
    if (permission == "save") return tr("integrations.may-save", "The open patch, or a copy under a new name in your Patches folder");
    return {};
}

juce::String asksNothing() { return tr("integrations.info-asks-nothing", "None: it asks Humus for nothing."); }

juce::String fileList(const std::vector<std::string>& files) {
    juce::StringArray named;
    for (std::size_t i = 0; i < files.size() && i < kFilesNamed; ++i) named.add(juce::String(files[i]));
    auto out = named.joinIntoString(", ");
    if (files.size() > kFilesNamed)
        out = trn("integrations.files-and-more", "{files} and {n} more", "{files} and {n} more", (int) (files.size() - kFilesNamed),
                  {{"files", out}});
    return out;
}

juce::String keptTag(Kept kept) {
    switch (kept) {
        case Kept::ModifiedByYou: return tr("integrations.tag-modified", "modified by you");
        case Kept::ChangedOutside: return tr("integrations.tag-changed", "changed outside Humus");
        case Kept::Original: break;
    }
    return {};
}

juce::String groupedFingerprint(const std::string& hex) {
    juce::StringArray groups;
    for (std::size_t at = 0; at < hex.size(); at += kFingerprintGroup) groups.add(juce::String(hex.substr(at, kFingerprintGroup)));
    return groups.joinIntoString(" ");
}

Summary summaryForInstall(const IntegrationPackage& package) {
    auto s = common(package.contents());
    const auto& m = package.contents().manifest;
    for (auto& p : s.permissions) {
        p.isNew = package.asksAnew(p.name);
        p.allowed = p.allowed && !p.isNew;
    }
    const auto version = package.replacing().empty()
                             ? juce::String(m.version)
                             : tr("integrations.info-replaces", "{version}, replacing {installed}",
                                  {{"version", juce::String(m.version)}, {"installed", juce::String(package.replacing())}});
    s.about.insert(s.about.begin() + 1, {tr("integrations.info-version", "Version"), version});
    s.facts.push_back({tr("integrations.info-files-label", "Files"), filesLine(package.contents().folder)});
    s.fingerprint = juce::String(package.fingerprint());
    s.facts.push_back({tr("integrations.info-fingerprint", "Fingerprint"), groupedFingerprint(package.fingerprint()), true});
    if (package.replacesChanges()) {
        s.replacesChanges = true;
        const auto files = fileList(package.changed());
        s.facts.push_back({tr("integrations.info-your-changes", "Your changes"),
                           tr("integrations.info-replaces-changes",
                              "You changed {files} since it was installed, and this replaces your changes. Keep mine leaves them as "
                              "they are.",
                              {{"files", files.isEmpty() ? tr("integrations.info-its-files", "its files") : files}})});
    }
    return s;
}

Summary summaryForInfo(const Installed& installed) {
    auto s = common(installed);
    if (installed.builtIn) return s;
    s.about.insert(s.about.begin() + 1, {tr("integrations.info-version", "Version"), juce::String(installed.manifest.version)});
    s.facts.push_back({tr("integrations.info-files-label", "Files"), filesLine(installed.folder)});
    const auto now = IntegrationTrust::fingerprintNow(installed);
    const auto r = IntegrationTrust::record(installed.manifest.id);
    s.fingerprint = juce::String(now);
    s.facts.push_back({tr("integrations.info-fingerprint", "Fingerprint"), groupedFingerprint(now), true});
    s.kept = IntegrationTrust::kept(installed);
    s.facts.push_back({tr("integrations.info-changes", "Changes"), changesLine(installed, s.kept)});
    s.canRestore = (s.kept == Kept::ModifiedByYou || s.kept == Kept::ChangedOutside) && IntegrationEdits::hasOriginal(installed.manifest.id);
    if (s.kept == Kept::ChangedOutside && !r.fingerprint.empty() && r.fingerprint != now)
        s.facts.push_back({tr("integrations.info-accepted", "Accepted"), groupedFingerprint(r.fingerprint) + "\n"
                               + tr("integrations.info-changed", "Its files changed since then."), true});
    if (!r.at.empty()) {
        const auto when = juce::Time::fromISO8601(juce::String(r.at)).toString(true, true, false);
        s.facts.push_back({tr("integrations.info-installed", "Installed"),
                           r.from.empty() ? when
                                          : tr("integrations.info-installed-from", "{when}, from {file}",
                                               {{"when", when}, {"file", fileAt(r.from).getFileName()}})});
    }
    return s;
}

juce::String summaryText(const Summary& summary) {
    juce::StringArray lines{summary.name, summary.warning};
    for (const auto& f : summary.about) lines.add(f.label + ": " + f.value);
    const auto permissions = tr("integrations.permissions", "Permissions") + ": ";
    if (summary.permissions.empty()) lines.add(permissions + asksNothing());
    for (const auto& p : summary.permissions) lines.add(permissions + p.title + ": " + p.words);
    for (const auto& f : summary.facts) lines.add(f.label + ": " + f.value);
    return lines.joinIntoString("\n");
}

}

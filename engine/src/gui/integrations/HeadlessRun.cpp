// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/HeadlessRun.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>

#include <juce_events/juce_events.h>

#include <HumBuildId.h>

#include "core/app/AppPaths.h"
#include "core/integrations/CommandInput.h"
#include "core/integrations/FolderCheck.h"
#include "core/integrations/IntegrationFiles.h"
#include "core/integrations/Runtimes.h"
#include "core/integrations/SettingValues.h"
#include "gui/api/ApiDesk.h"
#include "gui/app/AppSettings.h"
#include "gui/host/EngineHost.h"
#include "gui/host/HostAudioIo.h"
#include "gui/host/HostScheduler.h"
#include "gui/integrations/IntegrationRuntime.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationTrust.h"
#include "gui/integrations/IntegrationsStore.h"
#include "hum/Registry.h"

namespace hum::integrations {

namespace {

constexpr double kTickMs = 1000.0;
constexpr double kCancelGraceMs = 8000.0;
constexpr std::size_t kShownChars = 240;
constexpr int kBoxX = 240;
constexpr int kBoxY = 160;
constexpr const char* kSandboxName = "humus-integration-run";

class Sandbox {
public:
    explicit Sandbox(juce::File root) : root_(std::move(root)) {
        userRootForTesting() = root_.getChildFile("user");
        userRootForTesting().createDirectory();
        AppSettings::instance().useFile(root_.getChildFile("settings.xml"));
    }
    ~Sandbox() {
        userRootForTesting() = userRoot_;
        AppSettings::instance().useFile(settings_);
        IntegrationsStore::load();
    }
    Sandbox(const Sandbox&) = delete;
    Sandbox& operator=(const Sandbox&) = delete;

    juce::File made() const { return root_.getChildFile("made"); }

private:
    juce::File root_;
    juce::File userRoot_ = userRootForTesting();
    juce::File settings_ = AppSettings::fileForTesting();
};

std::string shown(std::string text) {
    for (auto& c : text)
        if (c == '\n' || c == '\r') c = ' ';
    return text.size() > kShownChars ? text.substr(0, kShownChars) + "..." : text;
}

const CommandSpec* commandNamed(const Manifest& m, const std::string& id) {
    for (const auto& c : m.contributes.commands)
        if (c.id == id) return &c;
    return nullptr;
}

const MenuSpec* menuOf(const Manifest& m, const std::string& command) {
    for (const auto& menu : m.contributes.menus)
        if (menu.command == command) return &menu;
    return nullptr;
}

std::string firstWord(const MenuSpec& menu, const std::string& key) {
    for (const auto& [k, words] : menu.when)
        if (k == key && !words.empty()) return words.front();
    return {};
}

void listCommands(const Manifest& m, std::ostream& out) {
    out << m.name << " offers:\n";
    for (const auto& c : m.contributes.commands) {
        const auto* menu = menuOf(m, c.id);
        out << "  " << c.id << " - " << c.title << " (" << (menu != nullptr ? "on a " + menu->on : std::string("settings only"))
            << ")\n";
    }
}

std::optional<Manifest> manifestIn(const std::string& folder, std::ostream& out) {
    const auto problems = folderProblems(folder, HUM_VERSION);
    for (const auto& p : problems) out << "problem: " << p << "\n";
    if (!problems.empty()) return std::nullopt;
    Manifest m;
    std::string error;
    if (!parseManifest(fileAt(folder).getChildFile("integration.json").loadFileAsString().toStdString(), m, error)) {
        out << "problem: " << error << "\n";
        return std::nullopt;
    }
    return m;
}

bool install(const Manifest& m, const HeadlessRun& run, std::string& error) {
    const auto dest = IntegrationsStore::folder().getChildFile(juce::String(m.id));
    for (const auto& relative : filesOf(run.folder, Counting::AsPacked)) {
        const auto into = dest.getChildFile(juce::String(relative));
        if (!into.getParentDirectory().createDirectory() || !fileAt(run.folder).getChildFile(juce::String(relative)).copyFileTo(into)) {
            error = "could not copy " + relative + " into " + pathOf(dest);
            return false;
        }
    }
    Installed placed;
    placed.folder = pathOf(dest);
    placed.manifest = m;
    if (error = IntegrationTrust::accept(placed, run.folder); !error.empty()) return false;
    IntegrationSettings::setOn(m.id, true);
    for (const auto& [key, value] : run.settings) {
        const auto* s = m.setting(key);
        if (s == nullptr) {
            error = "it has no setting " + key;
            return false;
        }
        if (s->type == kSecretType) IntegrationsStore::keepSecret(m.id, key, value);
        else IntegrationSettings::setValue(m.id, key, value);
    }
    IntegrationsStore::load();
    return true;
}

bool readyToRun(const Manifest& m, std::string& error) {
    if (const auto* s = m.setting(m.runtime.program);
        s != nullptr && IntegrationsStore::programFor(m, *s, IntegrationsStore::programFolders()).path.empty()) {
        error = "no " + (s->title.empty() ? s->key : s->title) + " found on this computer; pass --set " + s->key + "=<its path>";
        return false;
    }
    const auto missing = missingSettings(m, IntegrationsStore::readerFor(m, IntegrationsStore::Secrets::Values));
    if (missing.empty()) return true;
    error = "it needs the setting " + missing.front()->key + "; pass --set " + missing.front()->key + "=<value>";
    return false;
}

std::string boxNamed(EngineHost& host, const std::string& asked, std::string& error) {
    if (host.model().byName(asked) != nullptr) return asked;
    if (Registry::instance().isKnown(asked)) return host.addOrganism(asked, {kBoxX, kBoxY});
    error = "there is no box or class named " + asked;
    return {};
}

std::optional<json::Value> targetFor(EngineHost& host, const Manifest& m, const CommandSpec& c, const HeadlessRun& run,
                                     const juce::File& made, std::string& error) {
    const auto* menu = menuOf(m, c.id);
    auto target = json::Value::fromMembers({{"on", json::Value::fromString(menu != nullptr ? menu->on : "settings")}});
    const auto asked = !run.box.empty() ? run.box : menu != nullptr && menu->on == kOnBox ? firstWord(*menu, "class") : std::string();
    if (menu != nullptr && menu->on == kOnBox && asked.empty()) {
        error = c.id + " runs on a box: pass --box <class or box name>";
        return std::nullopt;
    }
    if (!asked.empty()) {
        const auto box = boxNamed(host, asked, error);
        if (box.empty()) return std::nullopt;
        target.set("box", json::Value::fromString(box));
    }
    if (menu != nullptr && menu->on == kOnSlot) target.set("slot", json::Value::fromString(firstWord(*menu, "slot")));
    if (c.result == kFileResult) {
        made.createDirectory();
        target.set("folder", json::Value::fromString(pathOf(made)));
    }
    return target;
}

std::optional<json::Value> inputFor(const CommandSpec& c, const std::string& typed, std::string& error) {
    const auto given = typed.empty() ? json::Value::fromMembers({}) : json::parse(typed);
    if (!given.isObject()) {
        error = "--input must be a JSON object, such as '{\"note\": \"C4\"}'";
        return std::nullopt;
    }
    auto input = filledInput(c.input, given);
    if (const auto problems = inputProblems(c.input, input); !problems.empty()) {
        error = "the input does not fit " + c.id + ": " + problems.front();
        return std::nullopt;
    }
    return input;
}

double nowMs() { return juce::Time::getMillisecondCounterHiRes(); }

std::optional<Outcome> converse(EngineHost& host, const Manifest& m, const CommandSpec& c, json::Value input, json::Value target,
                                double seconds, std::ostream& out, const Pump& pump) {
    ApiDesk desk(host);
    std::optional<Outcome> got;
    Runtimes runtimes(
        [](std::function<void()> job) { juce::MessageManager::callAsync(std::move(job)); }, IntegrationRuntime::resolveInstalled,
        [&desk, &out](const std::string&, const std::string& operation, const json::Value& arguments, Session::Reply reply) {
            out << "  humus <- " << operation << " " << shown(json::write(arguments)) << "\n";
            desk.submit(operation, arguments, [&out, reply = std::move(reply)](mcp::ToolAnswer a) {
                out << "  humus -> " << shown(a.text) << "\n";
                reply(a.text, a.isError);
            });
        },
        [] { return nowMs() / 1000.0; }, [&out](const std::string&, const std::string& line) { out << "  log: " << line << "\n"; },
        {});
    out << m.id << " " << m.version << ": " << c.id << " " << shown(json::write(input)) << " on " << shown(json::write(target)) << "\n";
    const auto call = runtimes.run(
        m.id, c.id, std::move(input), std::move(target),
        [&out](double fraction, const std::string& message) {
            out << "  progress " << (fraction < 0.0 ? std::string("...") : std::to_string((int) (fraction * 100.0)) + "%")
                << (message.empty() ? "" : ": " + message) << "\n";
        },
        [&got](Outcome o) { got = std::move(o); });
    const auto start = nowMs();
    auto ticked = start;
    std::optional<double> giveUpAt;
    pump([&] {
        if (got) return true;
        if (nowMs() - ticked >= kTickMs) {
            runtimes.tick();
            ticked = nowMs();
        }
        if (!giveUpAt && nowMs() - start > seconds * 1000.0) {
            out << "  no answer in " << seconds << " s: stopping it\n";
            runtimes.cancel(call);
            giveUpAt = nowMs() + kCancelGraceMs;
        }
        return giveUpAt && nowMs() >= *giveUpAt;
    });
    return got;
}

std::string madeFile(const Outcome& o) {
    if (o.structured["file"].isString()) return o.structured["file"].text();
    return juce::String(o.text).trim().upToFirstOccurrenceOf("\n", false, false).toStdString();
}

int report(const std::optional<Outcome>& got, const CommandSpec& c, std::ostream& out) {
    if (!got) {
        out << "error: it never answered\n";
        return 1;
    }
    if (!got->ok) {
        out << "error: " << (got->error.empty() ? got->text : got->error) << "\n";
        return 1;
    }
    if (c.result != kFileResult) {
        out << "answered: " << got->text << "\n";
        return 0;
    }
    const auto file = madeFile(*got);
    if (file.empty() || !fileAt(file).existsAsFile()) {
        out << "error: it answered without a file it made: " << shown(got->text) << "\n";
        return 1;
    }
    out << "made " << file << "\n";
    return 0;
}

void describePatch(const EngineHost& host, int undoBefore, std::ostream& out) {
    const auto boxes = host.model().organisms.size();
    out << "patch: tempo " << host.tempo() << ", " << boxes << (boxes == 1 ? " box (" : " boxes (");
    const char* gap = "";
    for (const auto& o : host.model().organisms) {
        out << gap << o.name;
        gap = ", ";
    }
    const auto steps = host.undoDepth() - undoBefore;
    out << "), " << steps << " undo step" << (steps == 1 ? "" : "s") << " from the integration\n";
}

int runIn(const Manifest& m, const CommandSpec& c, const HeadlessRun& run, const Sandbox& sandbox, std::ostream& out,
          const Pump& pump) {
    std::string error;
    if (!install(m, run, error) || !readyToRun(m, error)) {
        out << "error: " << error << "\n";
        return 1;
    }
    EngineHost::setHeadless();
    EngineHost::ignoreSavedDeviceFormat();
    EngineHost host(messageThreadScheduler(), nullAudioIo());
    if (!run.patch.empty() && !host.loadFile(run.patch, error)) {
        out << "error: could not open " << run.patch << ": " << error << "\n";
        return 1;
    }
    auto input = inputFor(c, run.input, error);
    auto target = input ? targetFor(host, m, c, run, sandbox.made(), error) : std::nullopt;
    if (!target) {
        out << "error: " << error << "\n";
        return 1;
    }
    const auto undoBefore = host.undoDepth();
    const auto code = report(converse(host, m, c, std::move(*input), std::move(*target), run.seconds, out, pump), c, out);
    describePatch(host, undoBefore, out);
    return code;
}

}

int runHeadless(const HeadlessRun& run, std::ostream& out, const Pump& pump) {
    const auto m = manifestIn(run.folder, out);
    if (!m) return 1;
    const auto* c = commandNamed(*m, run.command);
    if (c == nullptr) {
        if (!run.command.empty()) out << "error: " << m->id << " has no command " << run.command << "\n";
        listCommands(*m, out);
        return run.command.empty() ? 0 : 1;
    }
    const auto base = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(kSandboxName);
    const auto root = base.getChildFile(juce::String(m->id));
    if (!root.isAChildOf(base)) {
        out << "error: " << m->id << " cannot name a folder\n";
        return 1;
    }
    root.deleteRecursively();
    root.createDirectory();
    const Sandbox sandbox(root);
    const auto code = runIn(*m, *c, run, sandbox, out, pump);
    out << "sandbox: " << pathOf(root) << "\n";
    return code;
}

}

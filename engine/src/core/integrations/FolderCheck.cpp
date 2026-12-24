// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/FolderCheck.h"
#include "core/integrations/BuiltInManifests.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <system_error>

#include "core/app/PoFile.h"
#include "core/integrations/IntegrationFiles.h"
#include "core/integrations/IntegrationManifest.h"
#include "core/integrations/ManifestText.h"
#include "hum/FileBytes.h"

namespace hum::integrations {

namespace {

namespace fs = std::filesystem;

constexpr const char* kManifestName = "integration.json";
constexpr const char* kTemplateName = "integration.pot";

bool readText(const fs::path& path, std::string& out) {
    std::vector<std::uint8_t> bytes;
    if (!readFileBytes(utf8Text(path), bytes)) return false;
    out.assign(bytes.begin(), bytes.end());
    return true;
}

std::map<std::string, std::string> englishByKey(const Manifest& m) {
    std::map<std::string, std::string> out;
    for (const auto& s : manifestStrings(m)) out[s.key] = s.english;
    return out;
}

void checkTemplate(const fs::path& path, const std::map<std::string, std::string>& english, std::vector<std::string>& out) {
    std::string text;
    if (!readText(path, text)) return;
    std::map<std::string, std::string> found;
    for (const auto& e : parsePo(text).entries)
        if (!e.context.empty()) found[e.context] = e.id;
    if (found != english) out.push_back("translations/" + std::string(kTemplateName) + " does not match integration.json; make it again");
}

void checkLanguage(const fs::path& path, const std::string& code, const std::map<std::string, std::string>& english,
                   std::vector<std::string>& out) {
    std::string text;
    const auto where = "translations/" + code + "/" + kStringsFile + ": ";
    if (!readText(path, text)) {
        out.push_back(where + "cannot be read");
        return;
    }
    for (const auto& e : parsePo(text).entries) {
        if (e.context.empty() && e.id.empty()) continue;
        const auto it = english.find(e.key());
        if (it == english.end()) out.push_back(where + e.key() + " is not a string integration.json has");
        else if (it->second != e.id) out.push_back(where + e.key() + " translates older English: '" + e.id + "'");
        if (e.isPlural()) out.push_back(where + e.key() + " cannot have plural forms");
    }
}

void checkRuntimeFiles(const Manifest& m, const fs::path& folder, std::vector<std::string>& out) {
    const std::string slot = kIntegrationSlot;
    for (const auto& arg : m.runtime.args) {
        if (arg.rfind(slot + "/", 0) != 0) continue;
        std::error_code failed;
        if (!fs::exists(folder / utf8Path(arg.substr(slot.size() + 1)), failed))
            out.push_back("runtime arg " + arg + " names a file the folder does not have");
    }
}

}

std::vector<std::string> folderProblems(const std::string& folderPath, const std::string& appVersion) {
    std::vector<std::string> out;
    const auto folder = utf8Path(folderPath);
    std::string text;
    if (!readText(folder / kManifestName, text)) return {"the folder has no integration.json"};
    Manifest m;
    if (std::string why; !parseManifest(text, m, why)) return {"integration.json: " + why};
    const auto name = utf8Text(folder.filename().empty() ? folder.parent_path().filename() : folder.filename());
    if (m.id != name) out.push_back("its id is " + m.id + " but its folder is called " + name + "; they must match");
    if (const auto newer = incompatibility(m, appVersion); !newer.empty()) out.push_back("this integration " + newer);
    checkRuntimeFiles(m, folder, out);
    for (const auto& opaque : opaqueFiles(folderPath)) out.push_back(opaqueRefusal(opaque));
    const auto english = englishByKey(m);
    const auto translations = folder / "translations";
    checkTemplate(translations / kTemplateName, english, out);
    std::error_code failed;
    for (const auto& entry : fs::directory_iterator(translations, failed)) {
        if (!entry.is_directory()) continue;
        const auto code = utf8Text(entry.path().filename());
        const auto po = entry.path() / kStringsFile;
        if (fs::exists(po, failed)) checkLanguage(po, code, english, out);
    }
    return out;
}

std::vector<std::string> builtInProblems(const std::string& appTemplate) {
    std::vector<std::string> out;
    std::string text;
    const bool read = readText(utf8Path(appTemplate), text);
    std::map<std::string, std::string> found;
    for (const auto& e : parsePo(text).entries)
        if (!e.context.empty()) found[e.context] = e.id;
    for (const auto written : builtInManifests()) {
        Manifest m;
        if (std::string why; !parseManifest(written, m, why, ManifestFrom::App)) {
            out.push_back("a built-in integration.json: " + why);
            continue;
        }
        if (!read) {
            out.push_back(m.id + ": the app's template cannot be read");
            continue;
        }
        for (const auto& [key, english] : englishByKey(m))
            if (const auto it = found.find(key); it == found.end() || it->second != english)
                out.push_back(m.id + ": the app's template lacks " + key + " as integration.json writes it; make it again");
    }
    return out;
}

}

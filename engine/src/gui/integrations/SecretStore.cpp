// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/SecretStore.h"

#include <filesystem>
#include <iterator>
#include <utility>
#include <system_error>

#include <hum/FileBytes.h>

#include "core/app/AppPaths.h"
#include "core/json/Json.h"

namespace hum::integrations {

namespace {

constexpr const char* kTestFile = "secrets.json";

json::Value fileContents(const std::string& path) {
    auto in = openForReading(path);
    if (!in) return json::Value::fromMembers({});
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto v = json::parse(text);
    return v.isObject() ? v : json::Value::fromMembers({});
}

bool ownerOnly(const std::string& path) {
    std::error_code failed;
    if (!std::filesystem::exists(utf8Path(path), failed)) openForWriting(path);
    std::filesystem::permissions(utf8Path(path), std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
                                 std::filesystem::perm_options::replace, failed);
    return !failed;
}

std::string testFile() {
    const auto& root = userRootForTesting();
    return root == juce::File() ? std::string() : pathOf(root.getChildFile(kTestFile));
}

}

namespace secrets {

std::string serviceOf(const std::string& integration) { return "Humus integration " + integration; }

bool fileRead(const std::string& path, const std::string& name, std::string& out) {
    const auto all = fileContents(path);
    if (!all.has(name)) return false;
    out = all[name].text();
    return true;
}

bool fileWrite(const std::string& path, const std::string& name, const std::string& value) {
    json::Value::Members kept;
    const auto before = fileContents(path);
    for (const auto& [k, v] : before.members())
        if (k != name) kept.emplace_back(k, v);
    if (!value.empty()) kept.emplace_back(name, json::Value::fromString(value));
    const auto all = json::Value::fromMembers(std::move(kept));
    std::error_code failed;
    std::filesystem::create_directories(utf8Path(path).parent_path(), failed);
    if (!ownerOnly(path)) return false;
    auto out = openForWriting(path);
    out << json::write(all);
    return static_cast<bool>(out);
}

}

std::string SecretStore::read(const std::string& integration, const std::string& key) {
    std::string out;
    const auto service = secrets::serviceOf(integration);
    if (const auto file = testFile(); !file.empty()) secrets::fileRead(file, service + "/" + key, out);
    else secrets::systemRead(service, key, out);
    return out;
}

bool SecretStore::write(const std::string& integration, const std::string& key, const std::string& value) {
    const auto service = secrets::serviceOf(integration);
    if (const auto file = testFile(); !file.empty()) return secrets::fileWrite(file, service + "/" + key, value);
    return secrets::systemWrite(service, key, value);
}

}

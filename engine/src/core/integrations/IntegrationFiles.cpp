// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/IntegrationFiles.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <system_error>

#include "core/integrations/IntegrationManifest.h"
#include "core/integrations/Sha256.h"
#include "hum/FileBytes.h"

namespace hum::integrations {

namespace {

namespace fs = std::filesystem;

constexpr std::size_t kHeadBytes = 8;
constexpr std::size_t kChunkBytes = 1 << 16;
constexpr const char* kCompiled = "a compiled program or library";
constexpr const char* kArchive = "an archive";

struct Magic {
    std::string bytes;
    const char* why;
};

std::string bytesOf(std::initializer_list<int> values) {
    std::string out;
    for (const int v : values) out.push_back((char) (unsigned char) v);
    return out;
}

const std::vector<Magic>& magics() {
    static const std::vector<Magic> all{
        {bytesOf({0x7f, 'E', 'L', 'F'}), kCompiled},
        {bytesOf({0xfe, 0xed, 0xfa, 0xce}), kCompiled},
        {bytesOf({0xfe, 0xed, 0xfa, 0xcf}), kCompiled},
        {bytesOf({0xce, 0xfa, 0xed, 0xfe}), kCompiled},
        {bytesOf({0xcf, 0xfa, 0xed, 0xfe}), kCompiled},
        {bytesOf({0xca, 0xfe, 0xba, 0xbe}), kCompiled},
        {bytesOf({0xca, 0xfe, 0xba, 0xbf}), kCompiled},
        {bytesOf({'M', 'Z'}), kCompiled},
        {bytesOf({0x00, 'a', 's', 'm'}), "WebAssembly"},
        {bytesOf({'P', 'K', 0x03, 0x04}), kArchive},
        {bytesOf({'P', 'K', 0x05, 0x06}), kArchive},
        {bytesOf({0x1f, 0x8b}), kArchive},
        {bytesOf({'7', 'z', 0xbc, 0xaf, 0x27, 0x1c}), kArchive},
        {bytesOf({'R', 'a', 'r', '!'}), kArchive},
        {bytesOf({0xfd, '7', 'z', 'X', 'Z'}), kArchive},
        {bytesOf({0x28, 0xb5, 0x2f, 0xfd}), kArchive},
        {bytesOf({0xed, 0xab, 0xee, 0xdb}), "a package"},
    };
    return all;
}

std::string lastPart(const std::string& relative) {
    const auto slash = relative.find_last_of('/');
    return slash == std::string::npos ? relative : relative.substr(slash + 1);
}

std::string relativeOf(const fs::path& path, const fs::path& root) {
    auto out = utf8Text(path.lexically_relative(root));
    std::replace(out.begin(), out.end(), '\\', '/');
    return out;
}

bool skipped(const std::string& relative, Counting counting) {
    return counting == Counting::AsPacked ? leftOutOfInstall(relative) : madeByTheSystem(relative);
}

template <typename Visit>
void walk(const std::string& folder, Counting counting, Visit&& visit) {
    const auto root = utf8Path(folder);
    std::error_code failed;
    fs::recursive_directory_iterator it(root, fs::directory_options::none, failed);
    for (; !failed && it != fs::recursive_directory_iterator(); it.increment(failed)) {
        std::error_code unread;
        const auto relative = relativeOf(it->path(), root);
        const bool link = it->is_symlink(unread);
        const bool folderEntry = !link && it->is_directory(unread);
        if (skipped(relative + (folderEntry ? "/" : ""), counting)) {
            if (folderEntry) it.disable_recursion_pending();
            continue;
        }
        if (link || it->is_regular_file(unread)) visit(*it, relative);
    }
}

std::string headOf(const std::string& path) {
    auto in = openForReading(path);
    std::string head(kHeadBytes, '\0');
    in.read(head.data(), (std::streamsize) head.size());
    head.resize((std::size_t) std::max<std::streamsize>(in.gcount(), 0));
    return head;
}

std::string contentHash(const fs::directory_entry& entry) {
    Sha256 h;
    std::error_code failed;
    if (entry.is_symlink(failed)) {
        h.add("link:" + utf8Text(fs::read_symlink(entry.path(), failed)));
        return h.finishHex();
    }
    auto in = openForReading(utf8Text(entry.path()));
    std::string chunk(kChunkBytes, '\0');
    while (in.read(chunk.data(), (std::streamsize) chunk.size()) || in.gcount() > 0)
        h.add(chunk.data(), (std::size_t) in.gcount());
    return h.finishHex();
}

}

bool madeByTheSystem(const std::string& relative) {
    const auto name = lastPart(relative);
    return name == ".DS_Store" || name == "Thumbs.db" || name == "desktop.ini" || name.rfind("._", 0) == 0;
}

bool leftOutOfInstall(const std::string& relative) {
    if (relative.rfind("__MACOSX/", 0) == 0 || relative == "__MACOSX") return true;
    if (relative.rfind("__pycache__/", 0) == 0 || relative.find("/__pycache__/") != std::string::npos) return true;
    return madeByTheSystem(relative);
}

std::vector<std::string> filesOf(const std::string& folder, Counting counting) {
    std::vector<std::string> out;
    walk(folder, counting, [&out](const fs::directory_entry&, const std::string& relative) { out.push_back(relative); });
    std::sort(out.begin(), out.end());
    return out;
}

std::string fingerprintOf(const std::string& folder, Counting counting) { return fingerprintWhere(folder, counting, [](const std::string&) { return true; }); }

bool isCode(const std::string& relative) {
    if (relative == kManifestFile) return true;
    const auto extension = lowerExtension(relative);
    for (const char* data : {".json", ".yaml", ".yml", ".toml", ".txt", ".md", ".po", ".pot", ".csv", ".png", ".jpg", ".jpeg", ".gif",
                             ".webp", ".svg", ".wav", ".aif", ".aiff", ".flac", ".mp3", ".ogg", ".mid", ".midi"})
        if (extension == data) return false;
    return true;
}

std::string codeFingerprintOf(const std::string& folder) { return fingerprintWhere(folder, Counting::AsInstalled, isCode); }

std::string fingerprintWhere(const std::string& folder, Counting counting, const std::function<bool(const std::string&)>& counted) {
    std::vector<std::pair<std::string, std::string>> lines;
    walk(folder, counting, [&lines, &counted](const fs::directory_entry& entry, const std::string& relative) {
        if (counted(relative)) lines.emplace_back(relative, contentHash(entry));
    });
    std::sort(lines.begin(), lines.end());
    Sha256 all;
    for (const auto& [relative, hash] : lines) all.add(hash + "  " + relative + "\n");
    return all.finishHex();
}

std::string opaqueKind(const std::string& relative, std::string_view head) {
    const auto extension = lowerExtension(relative);
    if (extension == ".pyc" || extension == ".pyo") return "Python bytecode";
    for (const char* compiled : {".so", ".dylib", ".dll", ".exe", ".pyd", ".node"})
        if (extension == compiled) return kCompiled;
    for (const auto& m : magics())
        if (head.substr(0, m.bytes.size()) == std::string_view(m.bytes)) return m.why;
    return {};
}

std::vector<OpaqueFile> opaqueFiles(const std::string& folder) {
    std::vector<OpaqueFile> out;
    walk(folder, Counting::AsPacked, [&out](const fs::directory_entry& entry, const std::string& relative) {
        std::error_code failed;
        if (entry.is_symlink(failed)) out.push_back({relative, "a link"});
        else if (auto why = opaqueKind(relative, headOf(utf8Text(entry.path()))); !why.empty()) out.push_back({relative, why});
    });
    std::sort(out.begin(), out.end(), [](const OpaqueFile& a, const OpaqueFile& b) { return a.path < b.path; });
    return out;
}

std::string opaqueRefusal(const OpaqueFile& file) {
    return file.path + " is " + file.why + ", and Humus installs only code a person can read";
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/Recipe.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <system_error>
#include <utility>

#include "hum/FileBytes.h"

namespace hum::integrations {

namespace fs = std::filesystem;

namespace {

constexpr double kWholePercent = 100.0;
constexpr std::size_t kDetailLines = 3;

bool startsWithNoCase(std::string_view s, std::string_view prefix) {
    if (s.size() < prefix.size()) return false;
    for (std::size_t i = 0; i < prefix.size(); ++i)
        if (std::tolower((unsigned char) s[i]) != prefix[i]) return false;
    return true;
}

const std::string* valueOf(const std::string& slot, const Placeholders& values) {
    if (slot == kLinkSlot) return &values.link;
    if (slot == kFolderSlot) return &values.folder;
    if (slot == kFileSlot) return &values.file;
    const auto it = values.settings.find(slot.substr(1, slot.size() - 2));
    return it == values.settings.end() ? nullptr : &it->second;
}

std::string filledArg(const std::string& arg, const Placeholders& values) {
    std::string out;
    std::size_t from = 0;
    for (auto close = arg.find('}'); close != std::string::npos; close = arg.find('}', from)) {
        const auto open = arg.rfind('{', close);
        const bool slotted = open != std::string::npos && open >= from;
        const auto upTo = slotted ? open : close + 1;
        out.append(arg, from, upTo - from);
        if (slotted) {
            const auto slot = arg.substr(open, close - open + 1);
            const auto* value = valueOf(slot, values);
            out += value != nullptr ? *value : slot;
        }
        from = close + 1;
    }
    out.append(arg, from, std::string::npos);
    return out;
}

std::string trimmedLine(std::string line) {
    while (!line.empty() && std::isspace((unsigned char) line.back())) line.pop_back();
    std::size_t start = 0;
    while (start < line.size() && std::isspace((unsigned char) line[start])) ++start;
    return line.substr(start);
}

fs::path settled(const std::string& path) {
    std::error_code ec;
    auto p = fs::weakly_canonical(utf8Path(path), ec);
    return ec ? utf8Path(path).lexically_normal() : p;
}

bool existingFile(const std::string& path) {
    std::error_code ec;
    return !path.empty() && utf8Path(path).is_absolute() && fs::is_regular_file(utf8Path(path), ec);
}

bool leftover(const fs::path& p) {
    const auto name = utf8Text(p.filename());
    return name.empty() || name.front() == '.' || lowerExtension(name) == ".part" || lowerExtension(name) == ".ytdl";
}

Failure failureOf(const ProgramRun& r) {
    if (!r.started) return Failure::DidNotStart;
    if (r.stopped) return Failure::Stopped;
    if (r.timedOut) return Failure::TimedOut;
    if (r.overflowed) return Failure::TooMuchOutput;
    if (r.exitCode != 0) return Failure::ProgramFailed;
    return Failure::None;
}

std::string detailOf(const std::vector<std::string>& lines) {
    std::vector<std::string> last;
    for (auto it = lines.rbegin(); it != lines.rend() && last.size() < kDetailLines; ++it)
        if (auto t = trimmedLine(*it); !t.empty()) last.insert(last.begin(), std::move(t));
    std::string out;
    for (const auto& l : last) out += (out.empty() ? "" : "\n") + l;
    return out;
}

std::optional<std::string> lastCapture(const std::vector<std::string>& lines, const std::string& pattern) {
    if (pattern.empty()) return std::nullopt;
    const std::regex re(pattern);
    std::optional<std::string> found;
    std::smatch m;
    for (const auto& line : lines)
        if (std::regex_search(line, m, re) && m.size() > 1) found = m[1].str();
    return found;
}

bool namesFileOutside(const std::vector<std::string>& lines, const std::string& folder) {
    for (const auto& line : lines)
        if (const auto t = trimmedLine(line); existingFile(t) && !insideFolder(t, folder)) return true;
    return false;
}

}

bool linkAcceptable(std::string_view link) {
    if (link.empty() || link.size() > kLongestLink) return false;
    for (char c : link)
        if ((unsigned char) c <= ' ' || c == 0x7f) return false;
    std::size_t hostAt = 0;
    if (startsWithNoCase(link, "https://")) hostAt = 8;
    else if (startsWithNoCase(link, "http://")) hostAt = 7;
    else return false;
    return hostAt < link.size() && link[hostAt] != '/';
}

std::vector<std::string> expandArgs(const std::vector<std::string>& args, const Placeholders& values) {
    std::vector<std::string> out;
    out.reserve(args.size());
    for (const auto& arg : args) out.push_back(filledArg(arg, values));
    return out;
}

std::vector<std::string> launchLine(const std::string& program, const std::vector<std::string>& args,
                                    const std::string& searchPath) {
    std::vector<std::string> out;
#if !defined(_WIN32)
    if (!searchPath.empty()) {
        out.push_back("/usr/bin/env");
        out.push_back("PATH=" + searchPath);
    }
#endif
    out.push_back(program);
    out.insert(out.end(), args.begin(), args.end());
    return out;
}

std::optional<double> progressIn(const std::string& line, const std::regex& pattern) {
    std::smatch m;
    if (!std::regex_search(line, m, pattern) || m.size() < 2) return std::nullopt;
    const auto text = m[1].str();
    char* end = nullptr;
    const double percent = std::strtod(text.c_str(), &end);
    if (end == text.c_str()) return std::nullopt;
    return std::clamp(percent / kWholePercent, 0.0, 1.0);
}

bool insideFolder(const std::string& file, const std::string& folder) {
    if (file.empty() || folder.empty()) return false;
    const auto f = settled(file);
    const auto d = settled(folder);
    auto fi = f.begin();
    for (auto di = d.begin(); di != d.end(); ++di, ++fi) {
        if (di->empty() && std::next(di) == d.end()) break;
        if (fi == f.end() || *fi != *di) return false;
    }
    return fi != f.end();
}

std::set<std::string> filesIn(const std::string& folder) {
    std::set<std::string> out;
    std::error_code ec;
    for (fs::directory_iterator it(utf8Path(folder), ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec) && !leftover(it->path())) out.insert(utf8Text(it->path()));
    return out;
}

std::string fileFromLines(const std::vector<std::string>& lines, const std::string& folder) {
    for (auto it = lines.rbegin(); it != lines.rend(); ++it)
        if (const auto t = trimmedLine(*it); existingFile(t) && insideFolder(t, folder)) return t;
    return {};
}

std::string newestNewFile(const std::string& folder, const std::set<std::string>& before) {
    std::string best;
    fs::file_time_type bestTime{};
    std::error_code ec;
    for (const auto& f : filesIn(folder)) {
        if (before.count(f) != 0) continue;
        const auto t = fs::last_write_time(utf8Path(f), ec);
        if (ec) continue;
        if (best.empty() || t > bestTime) {
            best = f;
            bestTime = t;
        }
    }
    return best;
}

bool runnableProgram(const std::string& path) {
    if (!existingFile(path)) return false;
#if defined(_WIN32)
    return true;
#else
    std::error_code ec;
    const auto perms = fs::status(utf8Path(path), ec).permissions();
    if (ec) return false;
    return (perms & (fs::perms::owner_exec | fs::perms::group_exec | fs::perms::others_exec)) != fs::perms::none;
#endif
}

RecipeProvider::RecipeProvider(Manifest manifest, std::map<std::string, std::string> settings, std::string searchPath)
    : manifest_(std::move(manifest)), settings_(std::move(settings)), searchPath_(std::move(searchPath)) {}

ProviderInfo RecipeProvider::info() const { return {manifest_.id, manifest_.name, false}; }

const OfferSpec* RecipeProvider::offerFor(Service service, Want want) const {
    for (const auto& o : manifest_.offers)
        if (o.service == service && (service == Service::Hear || o.want == want)) return &o;
    return nullptr;
}

bool RecipeProvider::provides(Service service, Want want) const { return offerFor(service, want) != nullptr; }

std::string RecipeProvider::programFor(const OfferSpec& offer) const {
    const auto it = settings_.find(offer.program);
    return it == settings_.end() ? std::string() : it->second;
}

ProgramRun RecipeProvider::run(const OfferSpec& offer, const std::string& program, const Placeholders& values,
                               Context& context, std::vector<std::string>& lines) const {
    std::optional<std::regex> progress;
    if (!offer.progress.empty()) progress.emplace(offer.progress);
    std::deque<std::string> kept;
    auto filled = values;
    for (const auto& s : manifest_.settings)
        if (const auto it = settings_.find(s.key); s.fillsArgs() && it != settings_.end())
            filled.settings[s.key] = it->second;
    const auto argv = launchLine(program, expandArgs(offer.args, filled), searchPath_);
    const auto result = context.runProgram(argv, offer.timeoutSeconds, [&](const std::string& line) {
        if (progress)
            if (const auto f = progressIn(line, *progress)) context.progress(*f);
        kept.push_back(line);
        if (kept.size() > kKeptLines) kept.pop_front();
    });
    lines.assign(kept.begin(), kept.end());
    return result;
}

GetResult RecipeProvider::get(const GetRequest& request, Context& context) const {
    const auto* offer = offerFor(Service::Get, request.want);
    if (offer == nullptr) return {{}, Failure::NotOffered, {}};
    if (!linkAcceptable(request.link)) return {{}, Failure::BadLink, request.link};
    const auto program = programFor(*offer);
    if (!runnableProgram(program)) return {{}, Failure::NoProgram, program};
    std::error_code ec;
    fs::create_directories(utf8Path(request.folder), ec);
    const auto before = filesIn(request.folder);
    std::vector<std::string> lines;
    const auto ran = run(*offer, program, {request.link, request.folder, {}}, context, lines);
    if (const auto f = failureOf(ran); f != Failure::None) return {{}, f, detailOf(lines)};
    const auto file = offer->result.file == kNewestFile ? newestNewFile(request.folder, before)
                                                        : fileFromLines(lines, request.folder);
    if (!file.empty()) return {file, Failure::None, {}};
    if (namesFileOutside(lines, request.folder)) return {{}, Failure::OutsideFolder, detailOf(lines)};
    return {{}, Failure::NoResult, detailOf(lines)};
}

HearResult RecipeProvider::hear(const HearRequest& request, Context& context) const {
    HearResult out;
    const auto* offer = offerFor(Service::Hear, Want::Any);
    if (offer == nullptr || !existingFile(request.file)) {
        out.failure = Failure::NotOffered;
        return out;
    }
    const auto program = programFor(*offer);
    if (!runnableProgram(program)) {
        out.failure = Failure::NoProgram;
        out.detail = program;
        return out;
    }
    std::vector<std::string> lines;
    const auto ran = run(*offer, program, {{}, {}, request.file}, context, lines);
    if (const auto f = failureOf(ran); f != Failure::None) {
        out.failure = f;
        out.detail = detailOf(lines);
        return out;
    }
    if (const auto bpm = lastCapture(lines, offer->result.bpm)) {
        const double v = std::strtod(bpm->c_str(), nullptr);
        if (tempoPlausible(v)) out.beat = {v, 0, 1.0};
    }
    if (const auto key = lastCapture(lines, offer->result.key)) out.key = keyNamed(*key);
    if (!out.heardBeat() && !out.heardKey()) {
        out.failure = Failure::NoResult;
        out.detail = detailOf(lines);
    }
    return out;
}

}

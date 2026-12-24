// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "core/integrations/IntegrationManifest.h"
#include "core/integrations/Provider.h"

namespace hum::integrations {

inline constexpr std::size_t kLongestLink = 4096;
inline constexpr std::size_t kKeptLines = 400;

struct Placeholders {
    std::string link;
    std::string folder;
    std::string file;
    std::map<std::string, std::string> settings;
};

bool linkAcceptable(std::string_view link);
std::vector<std::string> expandArgs(const std::vector<std::string>& args, const Placeholders& values);
std::vector<std::string> launchLine(const std::string& program, const std::vector<std::string>& args,
                                    const std::string& searchPath);
std::optional<double> progressIn(const std::string& line, const std::regex& pattern);
bool insideFolder(const std::string& file, const std::string& folder);
std::set<std::string> filesIn(const std::string& folder);
std::string fileFromLines(const std::vector<std::string>& lines, const std::string& folder);
std::string newestNewFile(const std::string& folder, const std::set<std::string>& before);
bool runnableProgram(const std::string& path);

class RecipeProvider : public Provider {
public:
    RecipeProvider(Manifest manifest, std::map<std::string, std::string> settings, std::string searchPath);

    ProviderInfo info() const override;
    bool provides(Service service, Want want) const override;
    GetResult get(const GetRequest& request, Context& context) const override;
    HearResult hear(const HearRequest& request, Context& context) const override;

    const Manifest& manifest() const { return manifest_; }

private:
    const OfferSpec* offerFor(Service service, Want want) const;
    std::string programFor(const OfferSpec& offer) const;
    ProgramRun run(const OfferSpec& offer, const std::string& program, const Placeholders& values,
                   Context& context, std::vector<std::string>& lines) const;

    Manifest manifest_;
    std::map<std::string, std::string> settings_;
    std::string searchPath_;
};

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace hum::integrations {

struct Offer {
    std::string id;
    std::string name;
    std::string version;
    std::string description;
    std::int64_t size = 0;
    std::map<std::string, std::string> readMe;
    std::map<std::string, std::string> names;
    std::map<std::string, std::string> descriptions;
};

enum class Standing { NotInstalled, Installed, UpdateReady };

enum class OffersAnswer { Listed, NoneYet, Unreadable, Unreachable };

struct OffersReply {
    OffersAnswer answer = OffersAnswer::Unreachable;
    std::vector<Offer> offers;
};

OffersReply readOffers(int httpStatus, const std::string& body);
Standing standingOf(const Offer& offer, const std::string& installedVersion);
std::string nameIn(const Offer& offer);
std::string descriptionIn(const Offer& offer);
std::string readMeIn(const Offer& offer);

}

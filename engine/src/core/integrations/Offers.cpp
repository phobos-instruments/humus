// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/Offers.h"

#include <cstdint>
#include <utility>

#include "core/app/PageLanguage.h"
#include "core/app/Versions.h"
#include "core/json/Json.h"

namespace hum::integrations {

namespace {

constexpr int kOk = 200;
constexpr int kNotFound = 404;

std::map<std::string, std::string> textsOf(const json::Value& object) {
    std::map<std::string, std::string> out;
    for (const auto& [code, text] : object.members())
        if (text.isString() && !text.text().empty()) out[code] = text.text();
    return out;
}

void readTranslations(const json::Value& translations, Offer& offer) {
    for (const auto& [code, words] : translations.members()) {
        if (!words.isObject()) continue;
        if (const auto& name = words["name"]; name.isString() && !name.text().empty()) offer.names[code] = name.text();
        if (const auto& description = words["description"]; description.isString() && !description.text().empty())
            offer.descriptions[code] = description.text();
    }
}

bool readOffer(const json::Value& item, Offer& offer) {
    if (!item.isObject() || !item["id"].isString() || !item["version"].isString()) return false;
    offer.id = item["id"].text();
    offer.version = item["version"].text();
    if (offer.id.empty() || offer.version.empty()) return false;
    offer.name = item["name"].isString() && !item["name"].text().empty() ? item["name"].text() : offer.id;
    offer.description = item["description"].isString() ? item["description"].text() : std::string();
    offer.size = item["size"].isNumber() ? static_cast<std::int64_t>(item["size"].number()) : 0;
    offer.readMe = textsOf(item["readme"]);
    readTranslations(item["translations"], offer);
    return true;
}

std::string inLanguage(const std::map<std::string, std::string>& byLanguage, const std::string& english) {
    if (const auto it = byLanguage.find(pageLanguage()); !pageLanguage().empty() && it != byLanguage.end())
        return it->second;
    return english;
}

}

OffersReply readOffers(int httpStatus, const std::string& body) {
    OffersReply reply;
    if (httpStatus == kNotFound) {
        reply.answer = OffersAnswer::NoneYet;
        return reply;
    }
    if (httpStatus != kOk) return reply;
    const auto root = json::parse(body);
    if (!root.isObject() || !root["integrations"].isArray()) {
        reply.answer = OffersAnswer::Unreadable;
        return reply;
    }
    for (const auto& item : root["integrations"].items()) {
        Offer offer;
        if (readOffer(item, offer)) reply.offers.push_back(std::move(offer));
    }
    reply.answer = reply.offers.empty() ? OffersAnswer::NoneYet : OffersAnswer::Listed;
    return reply;
}

Standing standingOf(const Offer& offer, const std::string& installedVersion) {
    if (installedVersion.empty()) return Standing::NotInstalled;
    return compareVersions(installedVersion, offer.version) < 0 ? Standing::UpdateReady : Standing::Installed;
}

std::string nameIn(const Offer& offer) { return inLanguage(offer.names, offer.name); }

std::string descriptionIn(const Offer& offer) { return inLanguage(offer.descriptions, offer.description); }

std::string readMeIn(const Offer& offer) {
    const auto english = offer.readMe.find("en");
    return inLanguage(offer.readMe, english == offer.readMe.end() ? std::string() : english->second);
}

}

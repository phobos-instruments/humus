// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <set>
#include <string>

#include "gui/integrations/IntegrationsStore.h"

namespace hum::integrations {

enum class Held { No, Changed, Opaque };
enum class Kept { Original, ModifiedByYou, ChangedOutside };

struct TrustRecord {
    std::string fingerprint;
    std::string from;
    std::string at;
    Held held = Held::No;
    std::string code;
    std::string original;
};

class IntegrationTrust {
public:
    static TrustRecord record(const std::string& id);
    static std::string accept(const Installed& installed, const std::string& from);
    static std::string switchingOn(const Installed& installed);
    static std::string enforce(const Installed& installed);
    static std::string fingerprintNow(const Installed& installed);
    static Kept kept(const Installed& installed);
    static void forget(const std::string& id);
    static void forgetMissing(const std::set<std::string>& present);

private:
    static std::string acceptAs(const Installed& installed, const std::string& from, bool sameInstall);
};

}

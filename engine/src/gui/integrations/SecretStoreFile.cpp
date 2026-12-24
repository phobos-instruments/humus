// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/SecretStore.h"

#include "core/app/AppPaths.h"

namespace hum::integrations::secrets {

namespace {

std::string ownFile() { return pathOf(appDataDir().getChildFile("integration-secrets.json")); }

}

bool systemRead(const std::string& service, const std::string& account, std::string& out) {
    return fileRead(ownFile(), service + "/" + account, out);
}

bool systemWrite(const std::string& service, const std::string& account, const std::string& value) {
    return fileWrite(ownFile(), service + "/" + account, value);
}

}

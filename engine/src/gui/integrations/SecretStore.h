// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

namespace hum::integrations {

struct SecretStore {
    static std::string read(const std::string& integration, const std::string& key);
    static bool write(const std::string& integration, const std::string& key, const std::string& value);
};

namespace secrets {

std::string serviceOf(const std::string& integration);
bool systemRead(const std::string& service, const std::string& account, std::string& out);
bool systemWrite(const std::string& service, const std::string& account, const std::string& value);
bool fileRead(const std::string& path, const std::string& name, std::string& out);
bool fileWrite(const std::string& path, const std::string& name, const std::string& value);

}

}

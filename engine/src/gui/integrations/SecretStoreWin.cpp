// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/SecretStore.h"

#include <cstddef>
#include <string>

#include <windows.h>
#include <wincred.h>

namespace hum::integrations::secrets {

namespace {

std::wstring wide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int) s.size(), nullptr, 0);
    std::wstring out((std::size_t) n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int) s.size(), out.data(), n);
    return out;
}

}

bool systemRead(const std::string& service, const std::string& account, std::string& out) {
    const auto target = wide(service + "/" + account);
    PCREDENTIALW cred = nullptr;
    if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &cred)) return false;
    out.assign(reinterpret_cast<const char*>(cred->CredentialBlob), (std::size_t) cred->CredentialBlobSize);
    CredFree(cred);
    return true;
}

bool systemWrite(const std::string& service, const std::string& account, const std::string& value) {
    auto target = wide(service + "/" + account);
    if (value.empty()) return CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0) || GetLastError() == ERROR_NOT_FOUND;
    auto user = wide(account);
    CREDENTIALW c{};
    c.Type = CRED_TYPE_GENERIC;
    c.TargetName = target.data();
    c.UserName = user.data();
    c.CredentialBlobSize = (DWORD) value.size();
    c.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<char*>(value.data()));
    c.Persist = CRED_PERSIST_LOCAL_MACHINE;
    return CredWriteW(&c, 0) != FALSE;
}

}

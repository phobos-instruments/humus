// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/SecretStore.h"

#include <cstddef>

#include <Security/Security.h>

namespace hum::integrations::secrets {

namespace {

struct Owned {
    CFTypeRef ref = nullptr;
    ~Owned() {
        if (ref != nullptr) CFRelease(ref);
    }
};

CFStringRef cfText(const std::string& s) {
    return CFStringCreateWithBytes(kCFAllocatorDefault, reinterpret_cast<const UInt8*>(s.data()), (CFIndex) s.size(),
                                   kCFStringEncodingUTF8, false);
}

CFMutableDictionaryRef query(CFStringRef service, CFStringRef account) {
    auto q = CFDictionaryCreateMutable(kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(q, kSecClass, kSecClassGenericPassword);
    CFDictionarySetValue(q, kSecAttrService, service);
    CFDictionarySetValue(q, kSecAttrAccount, account);
    return q;
}

}

bool systemRead(const std::string& service, const std::string& account, std::string& out) {
    Owned s{cfText(service)}, a{cfText(account)};
    Owned q{query((CFStringRef) s.ref, (CFStringRef) a.ref)};
    auto* dict = (CFMutableDictionaryRef) q.ref;
    CFDictionarySetValue(dict, kSecReturnData, kCFBooleanTrue);
    CFDictionarySetValue(dict, kSecMatchLimit, kSecMatchLimitOne);
    Owned data;
    if (SecItemCopyMatching(dict, &data.ref) != errSecSuccess || data.ref == nullptr) return false;
    const auto bytes = (CFDataRef) data.ref;
    out.assign(reinterpret_cast<const char*>(CFDataGetBytePtr(bytes)), (std::size_t) CFDataGetLength(bytes));
    return true;
}

bool systemWrite(const std::string& service, const std::string& account, const std::string& value) {
    Owned s{cfText(service)}, a{cfText(account)};
    Owned q{query((CFStringRef) s.ref, (CFStringRef) a.ref)};
    auto* dict = (CFMutableDictionaryRef) q.ref;
    const auto gone = SecItemDelete(dict);
    if (value.empty()) return gone == errSecSuccess || gone == errSecItemNotFound;
    Owned data{CFDataCreate(kCFAllocatorDefault, reinterpret_cast<const UInt8*>(value.data()), (CFIndex) value.size())};
    CFDictionarySetValue(dict, kSecValueData, data.ref);
    CFDictionarySetValue(dict, kSecAttrLabel, s.ref);
    return SecItemAdd(dict, nullptr) == errSecSuccess;
}

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <string_view>

namespace hum {

inline constexpr std::string_view kKeyAddressPrefix = "/key/";
inline constexpr std::string_view kShiftKeyPrefix = "Shift+";
inline constexpr int kMaxFunctionKey = 24;
inline constexpr char32_t kFirstPrintableKey = 0x21;
inline constexpr char32_t kLastPrintableKey = 0x7e;

inline std::string keyAddress(const std::string& key) {
    return key.empty() ? std::string() : std::string(kKeyAddressPrefix) + key;
}

inline bool isKeyAddress(const std::string& address) {
    return address.size() > kKeyAddressPrefix.size()
        && address.compare(0, kKeyAddressPrefix.size(), kKeyAddressPrefix) == 0;
}

inline std::string keyOfAddress(const std::string& address) {
    return isKeyAddress(address) ? address.substr(kKeyAddressPrefix.size()) : std::string();
}

inline bool keyHasShift(const std::string& key) {
    return key.size() > kShiftKeyPrefix.size()
        && key.compare(0, kShiftKeyPrefix.size(), kShiftKeyPrefix) == 0;
}

inline std::string unshiftedKey(const std::string& key) {
    return keyHasShift(key) ? key.substr(kShiftKeyPrefix.size()) : key;
}

inline std::string keyNameFor(char32_t character, int functionKey, bool shift) {
    const std::string shiftPart = shift ? std::string(kShiftKeyPrefix) : std::string();
    if (functionKey >= 1 && functionKey <= kMaxFunctionKey)
        return shiftPart + "F" + std::to_string(functionKey);
    if (character >= U'a' && character <= U'z') character = character - U'a' + U'A';
    if (character >= U'A' && character <= U'Z') return shiftPart + std::string(1, (char) character);
    if (character >= kFirstPrintableKey && character <= kLastPrintableKey)
        return std::string(1, (char) character);
    return {};
}

}

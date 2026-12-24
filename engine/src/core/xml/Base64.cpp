// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/xml/Base64.h"

#include <cstddef>
#include <cstdint>

namespace hum::base64 {

namespace {

constexpr const char* kAlphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

int valueOf(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

bool isSpace(char c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t'; }

}

std::string encode(const std::uint8_t* data, std::size_t size) {
    std::string out;
    out.reserve((size + 2) / 3 * 4);
    for (std::size_t i = 0; i < size; i += 3) {
        const std::uint32_t a = data[i];
        const std::uint32_t b = i + 1 < size ? data[i + 1] : 0;
        const std::uint32_t c = i + 2 < size ? data[i + 2] : 0;
        const std::uint32_t triple = (a << 16) | (b << 8) | c;
        out += kAlphabet[(triple >> 18) & 63];
        out += kAlphabet[(triple >> 12) & 63];
        out += i + 1 < size ? kAlphabet[(triple >> 6) & 63] : '=';
        out += i + 2 < size ? kAlphabet[triple & 63] : '=';
    }
    return out;
}

std::size_t decodedSizeAtMost(std::string_view text) {
    std::size_t symbols = 0;
    for (char c : text)
        if (!isSpace(c) && c != '=') ++symbols;
    return symbols * 3 / 4;
}

bool decode(std::string_view text, std::vector<std::uint8_t>& out, std::size_t maxBytes) {
    out.clear();
    if (decodedSizeAtMost(text) > maxBytes) return false;
    out.reserve(decodedSizeAtMost(text));
    std::uint32_t buffer = 0;
    int bits = 0;
    int padding = 0;
    for (char c : text) {
        if (isSpace(c)) continue;
        if (c == '=') {
            ++padding;
            continue;
        }
        const int v = valueOf(c);
        if (v < 0 || padding > 0) {
            out.clear();
            return false;
        }
        buffer = (buffer << 6) | (std::uint32_t) v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back((std::uint8_t) ((buffer >> bits) & 0xff));
        }
    }
    if (padding > 2 || bits >= 6) {
        out.clear();
        return false;
    }
    return true;
}

}

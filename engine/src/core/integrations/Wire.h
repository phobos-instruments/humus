// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "core/json/Json.h"

namespace hum::integrations::wire {

inline constexpr std::size_t kLongestMessage = 1u << 20;
inline constexpr int kParseError = -32700;
inline constexpr int kInvalidRequest = -32600;
inline constexpr int kNoSuchMethod = -32601;
inline constexpr int kBadParams = -32602;
inline constexpr int kBusy = -32000;
inline constexpr int kStopped = -32001;

inline constexpr const char* kInitialize = "initialize";
inline constexpr const char* kInitialized = "notifications/initialized";
inline constexpr const char* kCall = "tools/call";
inline constexpr const char* kProgress = "notifications/progress";
inline constexpr const char* kCancelled = "notifications/cancelled";
inline constexpr const char* kLog = "notifications/message";
inline constexpr const char* kSettingsChanged = "humus/settingsChanged";
inline constexpr const char* kPing = "ping";

struct Message {
    enum class Kind { Request, Notification, Response, Broken };
    Kind kind = Kind::Broken;
    json::Value id;
    std::string method;
    json::Value params;
    json::Value result;
    json::Value error;
    std::string why;
};

Message read(std::string_view line);
std::string request(std::int64_t id, std::string_view method, json::Value params);
std::string notification(std::string_view method, json::Value params);
std::string reply(const json::Value& id, json::Value result);
std::string failure(const json::Value& id, int code, const std::string& message);

json::Value textResult(const std::string& text, bool isError);
std::string resultText(const json::Value& result);

}

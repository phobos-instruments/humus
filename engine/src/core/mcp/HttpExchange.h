// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace hum::mcp {

inline constexpr const char* kEndpointPath = "/mcp";
inline constexpr std::size_t kLargestBody = 1024 * 1024;
inline constexpr std::size_t kLargestHead = 16 * 1024;

struct HttpRequest {
    std::string method;
    std::string path;
    std::vector<std::pair<std::string, std::string>> headers;
    std::string body;

    std::string header(std::string_view name) const;
};

class RequestReader {
public:
    enum class State { NeedMore, Ready, Bad, TooBig };

    State feed(std::string_view bytes);
    const HttpRequest& request() const { return request_; }

private:
    State readHead();

    std::string buffer_;
    HttpRequest request_;
    bool headRead_ = false;
    std::size_t bodyLength_ = 0;
};

struct HttpResponse {
    int status = 200;
    std::string contentType;
    std::string body;
    std::vector<std::pair<std::string, std::string>> headers;

    std::string bytes() const;
};

bool hostAllowed(std::string_view host, int port);
bool originAllowed(std::string_view origin);

using RpcHandler = std::function<std::pair<bool, std::string>(std::string_view body)>;

HttpResponse route(const HttpRequest& request, int port, const RpcHandler& handleRpc);
HttpResponse refusal(RequestReader::State state);

}

// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/mcp/HttpExchange.h"

#include <algorithm>
#include <cctype>
#include <cstddef>

#include "hum/ParseInt.h"

namespace hum::mcp {

namespace {

constexpr const char* kHeadEnd = "\r\n\r\n";
constexpr const char* kJson = "application/json";
constexpr const char* kPlain = "text/plain; charset=utf-8";
constexpr int kLengthDigits = 9;

std::string lowered(std::string_view text) {
    std::string out(text);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return (char) std::tolower(c); });
    return out;
}

std::string_view trimmed(std::string_view text) {
    while (!text.empty() && std::isspace((unsigned char) text.front())) text.remove_prefix(1);
    while (!text.empty() && std::isspace((unsigned char) text.back())) text.remove_suffix(1);
    return text;
}

const char* reasonOf(int status) {
    switch (status) {
        case 200: return "OK";
        case 202: return "Accepted";
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 413: return "Payload Too Large";
        case 415: return "Unsupported Media Type";
        default: return "Error";
    }
}

HttpResponse plain(int status, std::string text) { return {status, kPlain, std::move(text), {}}; }

bool localName(std::string_view name) { return name == "127.0.0.1" || name == "localhost" || name == "[::1]"; }

}

std::string HttpRequest::header(std::string_view name) const {
    const auto wanted = lowered(name);
    for (const auto& [key, value] : headers)
        if (key == wanted) return value;
    return {};
}

RequestReader::State RequestReader::readHead() {
    const auto end = buffer_.find(kHeadEnd);
    if (end == std::string::npos) return buffer_.size() > kLargestHead ? State::TooBig : State::NeedMore;
    std::string_view head(buffer_.data(), end);
    const auto lineEnd = head.find("\r\n");
    const auto requestLine = head.substr(0, lineEnd);
    const auto firstSpace = requestLine.find(' ');
    const auto secondSpace = requestLine.find(' ', firstSpace + 1);
    if (firstSpace == std::string_view::npos || secondSpace == std::string_view::npos) return State::Bad;
    request_.method = std::string(requestLine.substr(0, firstSpace));
    request_.path = std::string(requestLine.substr(firstSpace + 1, secondSpace - firstSpace - 1));
    if (const auto query = request_.path.find('?'); query != std::string::npos) request_.path.resize(query);
    for (auto rest = lineEnd == std::string_view::npos ? std::string_view() : head.substr(lineEnd + 2); !rest.empty();) {
        const auto next = rest.find("\r\n");
        const auto line = rest.substr(0, next);
        rest = next == std::string_view::npos ? std::string_view() : rest.substr(next + 2);
        const auto colon = line.find(':');
        if (colon == std::string_view::npos) return State::Bad;
        request_.headers.push_back({lowered(trimmed(line.substr(0, colon))), std::string(trimmed(line.substr(colon + 1)))});
    }
    const auto length = request_.header("content-length");
    const int parsed = length.empty() ? 0 : parseBoundedInt(length, kLengthDigits);
    if (parsed < 0) return State::Bad;
    if ((std::size_t) parsed > kLargestBody) return State::TooBig;
    bodyLength_ = (std::size_t) parsed;
    buffer_.erase(0, end + 4);
    headRead_ = true;
    return State::NeedMore;
}

RequestReader::State RequestReader::feed(std::string_view bytes) {
    buffer_.append(bytes);
    if (!headRead_) {
        const auto state = readHead();
        if (state != State::NeedMore || !headRead_) return state;
    }
    if (buffer_.size() < bodyLength_) return State::NeedMore;
    request_.body = buffer_.substr(0, bodyLength_);
    return State::Ready;
}

std::string HttpResponse::bytes() const {
    std::string out = "HTTP/1.1 " + std::to_string(status) + " " + reasonOf(status) + "\r\n";
    if (!contentType.empty()) out += "Content-Type: " + contentType + "\r\n";
    for (const auto& [key, value] : headers) out += key + ": " + value + "\r\n";
    out += "Content-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n";
    return out + body;
}

bool hostAllowed(std::string_view host, int port) {
    const auto colon = host.rfind(':');
    if (colon == std::string_view::npos || host.back() == ']') return localName(host);
    return localName(host.substr(0, colon)) && host.substr(colon + 1) == std::to_string(port);
}

bool originAllowed(std::string_view origin) {
    if (origin.empty()) return true;
    for (const char* scheme : {"http://", "https://"}) {
        const std::string_view prefix(scheme);
        if (origin.substr(0, prefix.size()) != prefix) continue;
        auto rest = origin.substr(prefix.size());
        if (const auto colon = rest.rfind(':'); colon != std::string_view::npos && rest.back() != ']') rest = rest.substr(0, colon);
        return localName(rest);
    }
    return false;
}

HttpResponse refusal(RequestReader::State state) {
    if (state == RequestReader::State::TooBig) return plain(413, "the request is too large");
    return plain(400, "not an HTTP request Humus understands");
}

HttpResponse route(const HttpRequest& request, int port, const RpcHandler& handleRpc) {
    if (request.path != kEndpointPath) return plain(404, "Humus answers MCP at /mcp");
    if (!hostAllowed(request.header("host"), port)) return plain(403, "Humus answers on this computer only");
    if (!originAllowed(request.header("origin"))) return plain(403, "web pages cannot talk to Humus");
    if (request.method != "POST") {
        auto refused = plain(405, "send MCP requests with POST");
        refused.headers.push_back({"Allow", "POST"});
        return refused;
    }
    if (lowered(request.header("content-type")).rfind(kJson, 0) != 0) return plain(415, "send JSON");
    const auto [hasBody, body] = handleRpc(request.body);
    if (!hasBody) return {202, {}, {}, {}};
    return {200, kJson, body, {}};
}

}

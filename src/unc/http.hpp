#pragma once

#include <string>
#include <utility>
#include <vector>

namespace HTTP {

struct Response {
    int status = 0;
    std::string body;
    std::vector<std::pair<std::string, std::string>> headers;
    std::string error;
};

struct Request {
    std::string method = "GET";
    std::string url;
    std::vector<std::pair<std::string, std::string>> headers;
    std::string body;
    int timeout_ms = 15000;
    bool follow_redirects = true;
};

Response Send(const Request& req);

}  // namespace HTTP

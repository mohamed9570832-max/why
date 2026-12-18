#include "unc/http.hpp"
#include "core/console.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <winhttp.h>

#include <algorithm>
#include <cstring>
#include <sstream>

#pragma comment(lib, "winhttp.lib")

namespace HTTP {

namespace {

std::wstring Widen(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring out(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), out.data(), n);
    return out;
}

std::string Narrow(const std::wstring& s) {
    if (s.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(),
                                nullptr, 0, nullptr, nullptr);
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(),
                        out.data(), n, nullptr, nullptr);
    return out;
}

// Parse "scheme://host[:port]/path"
struct ParsedUrl {
    bool https = true;
    std::string host;
    int port = 0;      // 0 = default for scheme
    std::string path = "/";
};

bool ParseUrl(const std::string& url, ParsedUrl& out) {
    auto scheme_end = url.find("://");
    if (scheme_end == std::string::npos) return false;
    auto scheme = url.substr(0, scheme_end);
    out.https = (scheme == "https");

    auto rest = url.substr(scheme_end + 3);
    auto slash = rest.find('/');
    std::string host_port = (slash == std::string::npos) ? rest : rest.substr(0, slash);
    out.path = (slash == std::string::npos) ? "/" : rest.substr(slash);

    auto colon = host_port.find(':');
    if (colon == std::string::npos) {
        out.host = host_port;
    } else {
        out.host = host_port.substr(0, colon);
        out.port = std::stoi(host_port.substr(colon + 1));
    }
    return true;
}

}  // namespace

Response Send(const Request& req) {
    Response resp;

    ParsedUrl url;
    if (!ParseUrl(req.url, url)) {
        resp.error = "invalid URL";
        return resp;
    }

    HINTERNET hSession = WinHttpOpen(L"RobRush/1.0",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) {
        resp.error = "WinHttpOpen failed";
        return resp;
    }

    WinHttpSetTimeouts(hSession, req.timeout_ms, req.timeout_ms,
                       req.timeout_ms, req.timeout_ms);

    HINTERNET hConnect = WinHttpConnect(hSession,
        Widen(url.host).c_str(),
        static_cast<INTERNET_PORT>(url.port),
        0);
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        resp.error = "WinHttpConnect failed";
        return resp;
    }

    DWORD flags = url.https ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET hRequest = WinHttpOpenRequest(hConnect,
        Widen(req.method).c_str(),
        Widen(url.path).c_str(),
        nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        resp.error = "WinHttpOpenRequest failed";
        return resp;
    }

    // Headers
    std::wostringstream hs;
    for (const auto& [k, v] : req.headers) {
        hs << Widen(k) << L": " << Widen(v) << L"\r\n";
    }
    auto header_wide = hs.str();
    if (!header_wide.empty()) {
        WinHttpAddRequestHeaders(hRequest, header_wide.c_str(),
                                 static_cast<DWORD>(-1L),
                                 WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
    }

    // Body
    LPVOID body_ptr = req.body.empty() ? WINHTTP_NO_REQUEST_DATA
                                        : const_cast<char*>(req.body.data());
    DWORD body_len = static_cast<DWORD>(req.body.size());

    if (!WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                            body_ptr, body_len, body_len, 0)) {
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        resp.error = "WinHttpSendRequest failed";
        return resp;
    }

    if (!WinHttpReceiveResponse(hRequest, nullptr)) {
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        resp.error = "WinHttpReceiveResponse failed";
        return resp;
    }

    // Status
    DWORD status = 0;
    DWORD status_len = sizeof(status);
    WinHttpQueryHeaders(hRequest,
        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_len, WINHTTP_NO_HEADER_INDEX);
    resp.status = static_cast<int>(status);

    // Headers (raw dump, then split on ':' per line)
    DWORD header_size = 0;
    WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_RAW_HEADERS_CRLF,
                        WINHTTP_HEADER_NAME_BY_INDEX, nullptr, &header_size,
                        WINHTTP_NO_HEADER_INDEX);
    if (header_size) {
        std::wstring raw(header_size / sizeof(wchar_t), L'\0');
        if (WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_RAW_HEADERS_CRLF,
                                WINHTTP_HEADER_NAME_BY_INDEX,
                                raw.data(), &header_size, WINHTTP_NO_HEADER_INDEX)) {
            auto narrow = Narrow(raw);
            std::istringstream ss(narrow);
            std::string line;
            while (std::getline(ss, line)) {
                auto colon = line.find(':');
                if (colon != std::string::npos) {
                    auto k = line.substr(0, colon);
                    auto v = line.substr(colon + 1);
                    while (!v.empty() && (v[0] == ' ' || v[0] == '\t')) v.erase(0, 1);
                    resp.headers.emplace_back(k, v);
                }
            }
        }
    }

    // Body
    DWORD available = 0;
    while (WinHttpQueryDataAvailable(hRequest, &available) && available > 0) {
        std::string chunk(available, '\0');
        DWORD read = 0;
        if (!WinHttpReadData(hRequest, chunk.data(), available, &read)) break;
        chunk.resize(read);
        resp.body += chunk;
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    return resp;
}

}  // namespace HTTP

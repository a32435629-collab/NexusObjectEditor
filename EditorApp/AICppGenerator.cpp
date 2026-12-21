#include "AICppGenerator.h"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>

#include <algorithm>
#include <sstream>
#include <vector>

#pragma comment(lib, "winhttp.lib")

namespace nexus::editor {
namespace {

std::wstring widen(const std::string& value) {
    if (value.empty()) return {};
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                                           static_cast<int>(value.size()), nullptr, 0);
    if (count <= 0) return {};
    std::wstring result(static_cast<std::size_t>(count), L'\\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                        static_cast<int>(value.size()), result.data(), count);
    return result;
}

std::string narrow(const std::wstring& value) {
    if (value.empty()) return {};
    const int count = WideCharToMultiByte(CP_UTF8, 0, value.data(),
                                           static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (count <= 0) return {};
    std::string result(static_cast<std::size_t>(count), '\\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()),
                        result.data(), count, nullptr, nullptr);
    return result;
}

std::string jsonEscape(const std::string& value) {
    std::string out;
    out.reserve(value.size() + 16);
    for (unsigned char c : value) {
        switch (c) {
        case '\\': out += "\\\\"; break;
        case '"': out += "\\\""; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                static constexpr char hex[] = "0123456789abcdef";
                out += "\\u00";
                out += hex[c >> 4];
                out += hex[c & 15];
            } else out += static_cast<char>(c);
        }
    }
    return out;
}

bool parseJsonString(const std::string& json, std::size_t quote, std::string& out) {
    if (quote >= json.size() || json[quote] != '"') return false;
    out.clear();
    for (std::size_t i = quote + 1; i < json.size(); ++i) {
        char c = json[i];
        if (c == '"') return true;
        if (c != '\\') { out += c; continue; }
        if (++i >= json.size()) return false;
        c = json[i];
        switch (c) {
        case '"': out += '"'; break;
        case '\\': out += '\\'; break;
        case '/': out += '/'; break;
        case 'n': out += '\n'; break;
        case 'r': out += '\r'; break;
        case 't': out += '\t'; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        case 'u': {
            if (i + 4 >= json.size()) return false;
            unsigned value = 0;
            for (int n = 0; n < 4; ++n) {
                const char h = json[++i];
                value <<= 4;
                if (h >= '0' && h <= '9') value |= static_cast<unsigned>(h - '0');
                else if (h >= 'a' && h <= 'f') value |= static_cast<unsigned>(h - 'a' + 10);
                else if (h >= 'A' && h <= 'F') value |= static_cast<unsigned>(h - 'A' + 10);
                else return false;
            }
            if (value <= 0x7f) out += static_cast<char>(value);
            else if (value <= 0x7ff) {
                out += static_cast<char>(0xc0 | (value >> 6));
                out += static_cast<char>(0x80 | (value & 0x3f));
            } else {
                out += static_cast<char>(0xe0 | (value >> 12));
                out += static_cast<char>(0x80 | ((value >> 6) & 0x3f));
                out += static_cast<char>(0x80 | (value & 0x3f));
            }
            break;
        }
        default: return false;
        }
    }
    return false;
}

std::string extractContent(const std::string& json) {
    const std::string key = "\\"content\\"";
    const auto keyPos = json.find(key);
    if (keyPos == std::string::npos) return {};
    const auto colon = json.find(':', keyPos + key.size());
    if (colon == std::string::npos) return {};
    const auto quote = json.find('"', colon + 1);
    std::string result;
    if (quote == std::string::npos || !parseJsonString(json, quote, result)) return {};
    return result;
}

} // namespace

bool AICppGenerator::generate(const std::string& apiKey, const std::string& model,
                              const std::string& prompt, std::string& generatedCode,
                              std::string& error) {
    generatedCode.clear();
    error.clear();
    if (apiKey.empty()) { error = "Enter an OpenAI API key."; return false; }
    if (prompt.empty()) { error = "Describe the C++ menu you want to generate."; return false; }

    const std::string selectedModel = model.empty() ? "gpt-4.1-mini" : model;
    const std::string body =
        "{\\"model\\":\\"" + jsonEscape(selectedModel) + "\\",\\"temperature\\":0.2,"
        "\\"messages\\":[{\\"role\\":\\"system\\",\\"content\\":\\"You are a senior C++ UI engineer. "
        "Generate complete, compilable C++ source code for a user interface menu. Return only source code, "
        "without Markdown fences. Prefer self-contained code and clearly state required libraries in comments. "
        "Never include API keys or secrets.\\"
        "},{\\"role\\":\\"user\\",\\"content\\":\\"" + jsonEscape(prompt) + "\\"}]}";

    HINTERNET session = WinHttpOpen(L"NexusObjectEditor/1.0",
                                    WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) { error = "WinHTTP initialization failed."; return false; }
    WinHttpSetTimeouts(session, 10000, 10000, 30000, 120000);

    HINTERNET connection = WinHttpConnect(session, L"api.openai.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connection) {
        error = "Could not connect to api.openai.com.";
        WinHttpCloseHandle(session);
        return false;
    }
    HINTERNET request = WinHttpOpenRequest(connection, L"POST", L"/v1/chat/completions",
                                            nullptr, WINHTTP_NO_REFERER,
                                            WINHTTP_DEFAULT_ACCEPT_TYPES,
                                            WINHTTP_FLAG_SECURE);
    if (!request) {
        error = "Could not create the HTTPS request.";
        WinHttpCloseHandle(connection); WinHttpCloseHandle(session);
        return false;
    }

    const std::wstring auth = L"Authorization: Bearer " + widen(apiKey) + L"\\r\\n";
    const wchar_t* headers = L"Content-Type: application/json; charset=utf-8\\r\\n";
    std::wstring allHeaders = headers;
    allHeaders += auth;
    const BOOL sent = WinHttpSendRequest(request, allHeaders.c_str(),
        static_cast<DWORD>(allHeaders.size()), const_cast<char*>(body.data()),
        static_cast<DWORD>(body.size()), static_cast<DWORD>(body.size()), 0);
    bool ok = sent && WinHttpReceiveResponse(request, nullptr);
    std::string response;
    if (ok) {
        DWORD available = 0;
        do {
            available = 0;
            if (!WinHttpQueryDataAvailable(request, &available)) { ok = false; break; }
            if (available == 0) break;
            std::vector<char> chunk(available);
            DWORD read = 0;
            if (!WinHttpReadData(request, chunk.data(), available, &read)) { ok = false; break; }
            response.append(chunk.data(), read);
        } while (available > 0);
    }

    DWORD status = 0, statusSize = sizeof(status);
    if (ok) WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize,
                                WINHTTP_NO_HEADER_INDEX);
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);

    if (!ok) { error = "The API request failed. Check your connection and try again."; return false; }
    if (status < 200 || status >= 300) {
        error = "OpenAI API returned HTTP " + std::to_string(status) + ". Check the key, model and API quota.";
        return false;
    }
    generatedCode = extractContent(response);
    if (generatedCode.empty()) {
        error = "The API response did not contain generated code.";
        return false;
    }
    const auto first = generatedCode.find_first_not_of(" \\t\\r\\n");
    if (first != std::string::npos && generatedCode.compare(first, 3, "```") == 0) {
        const auto lineEnd = generatedCode.find('\\n', first);
        const auto endFence = generatedCode.rfind("```");
        if (lineEnd != std::string::npos && endFence > lineEnd)
            generatedCode = generatedCode.substr(lineEnd + 1, endFence - lineEnd - 1);
    }
    return true;
}

} // namespace nexus::editor

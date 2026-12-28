#pragma once

// Небольшой локальный HTTP-сервер для демонстрации в аудитории.
// Один запрос на соединение. Поддержка HTTP/1.0 и HTTP/1.1 с Content-Length.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#ifdef _MSC_VER
#pragma comment(lib, "Ws2_32.lib")
#endif
#else
#include <arpa/inet.h>
#include <csignal>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>

namespace http {
using std::string;

struct Request {
    string method, path, type, body;
};

struct Response {
    int status;
    string body;
    string type = "application/json; charset=utf-8";
    string allow = "";
};

// Все сообщения об ошибках заданы в программе. Ввод не подставляется в JSON.
inline Response error(int status, const string& message, const string& allow = "") {
    return {status, "{\"error\":\"" + message + "\"}",
            "application/json; charset=utf-8", allow};
}

inline Response file(const char* name, const string& type) {
    // Имя файла выбирает только обработчик маршрута.
    std::ifstream input(name, std::ios::binary);
#ifdef _WIN32
    if (!input) {
        std::wstring path(32768, L'\0');
        auto size = GetModuleFileNameW(nullptr, path.data(), DWORD(path.size()));
        path.resize(size);
        input.open(std::filesystem::path(path).parent_path() / name, std::ios::binary);
    }
#endif
    if (!input) return error(500, "Нет файла документации. Проверьте комплект проекта.");
    std::ostringstream bytes;
    bytes << input.rdbuf();
    return {200, bytes.str(), type};
}

namespace detail {
#ifdef _WIN32
using Socket = SOCKET;
constexpr Socket invalid = INVALID_SOCKET;
inline void closeSocket(Socket s) { closesocket(s); }
#else
using Socket = int;
constexpr Socket invalid = -1;
inline void closeSocket(Socket s) { close(s); }
#endif

inline void setTimeout(Socket s) {
#ifdef _WIN32
    DWORD timeout = 3000;
#else
    timeval timeout{3, 0};
#endif
    auto data = reinterpret_cast<const char*>(&timeout);
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, data, sizeof(timeout));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, data, sizeof(timeout));
}

inline string trim(const string& s) {
    const auto start = s.find_first_not_of(" \t\r");
    if (start == string::npos) return {};
    return s.substr(start, s.find_last_not_of(" \t\r") - start + 1);
}

inline string lower(string s) {
    for (char& ch : s)
        if (ch >= 'A' && ch <= 'Z') ch = char(ch - 'A' + 'a');
    return s;
}

inline const char* reason(int code) {
    switch (code) {
        case 200: return "OK";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 413: return "Content Too Large";
        case 415: return "Unsupported Media Type";
        case 431: return "Request Header Fields Too Large";
        default:  return "Internal Server Error";
    }
}

inline void sendResponse(Socket client, const Response& response, bool head) {
    std::ostringstream stream;
    stream << "HTTP/1.1 " << response.status << ' ' << reason(response.status)
           << "\r\nContent-Type: " << response.type
           << "\r\nContent-Length: " << response.body.size()
           << "\r\nCache-Control: no-store\r\nConnection: close\r\n";
    if (!response.allow.empty()) stream << "Allow: " << response.allow << "\r\n";
    stream << "\r\n";
    if (!head) stream << response.body;
    const auto output = stream.str();
    size_t sent = 0;
    while (sent < output.size()) {
        auto count = send(client, output.data() + sent, int(output.size() - sent), 0);
        if (count <= 0) return;
        sent += size_t(count);
    }
}

using Handler = Response (*)(const Request&);

inline Response readRequest(Socket client, Request& req, Handler handle) {
    constexpr size_t headerLimit = 8192, bodyLimit = 256;
    string raw;
    std::array<char, 2048> buffer{};
    auto receive = [&]() {
        auto count = recv(client, buffer.data(), int(buffer.size()), 0);
        if (count <= 0) return false;
        raw.append(buffer.data(), size_t(count));
        return true;
    };
    size_t end = 0;
    while ((end = raw.find("\r\n\r\n")) == string::npos) {
        if (raw.size() > headerLimit + 3)
            return error(431, "Слишком длинные заголовки.");
        if (!receive()) return error(400, "Заголовки не получены.");
    }
    if (end > headerLimit) return error(431, "Слишком длинные заголовки.");

    std::istringstream headers(raw.substr(0, end));
    string line, version, extra;
    std::getline(headers, line);
    std::istringstream first(line);
    if (!(first >> req.method >> req.path >> version) || first >> extra ||
        (version != "HTTP/1.0" && version != "HTTP/1.1"))
        return error(400, "Неверная строка запроса.");

    if (req.method == "POST")
        std::cout << "\n" << req.method << " " << req.path << std::endl;

    size_t length = 0;
    bool hasLength = false, hasType = false;
    while (std::getline(headers, line)) {
        const auto sep = line.find(':');
        if (sep == string::npos || sep == 0) return error(400, "Неверный заголовок.");
        const string key = lower(trim(line.substr(0, sep)));
        const string value = trim(line.substr(sep + 1));
        if (key == "content-length") {
            const char* last = value.data() + value.size();
            auto parsed = std::from_chars(value.data(), last, length);
            if (hasLength || parsed.ec != std::errc{} || parsed.ptr != last)
                return error(400, "Неверный Content-Length.");
            hasLength = true;
        } else if (key == "content-type") {
            if (hasType) return error(400, "Повторяется Content-Type.");
            req.type = lower(trim(value.substr(0, value.find(';'))));
            hasType = true;
        } else if (key == "transfer-encoding") {
            return error(400, "Передайте тело с Content-Length.");
        }
    }
    if (length > bodyLimit) return error(413, "Тело запроса больше 256 байт.");
    const size_t start = end + 4;
    while (raw.size() < start + length)
        if (!receive()) return error(400, "Тело запроса не получено полностью.");
    req.body = raw.substr(start, length);
    return handle(req);
}

inline int listenLocal(std::uint16_t port, Handler handle) {
    Socket server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == invalid) {
        std::cerr << "Не удалось создать сокет.\n";
        return 1;
    }
    int yes = 1;
#ifdef _WIN32
    setsockopt(server, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
               reinterpret_cast<const char*>(&yes), sizeof(yes));
#else
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#endif
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port);
    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 ||
        listen(server, 16) != 0) {
        std::cerr << "Не удалось открыть порт " << port
                  << ". Закройте другую копию сервера и повторите запуск.\n";
        closeSocket(server);
        return 1;
    }
    std::cout << "HTTP-сервер запущен на 127.0.0.1:" << port << "\n"
              << "Swagger UI: http://127.0.0.1:" << port << "/swagger\n"
              << "Для остановки нажмите Ctrl+C.\n" << std::flush;
    for (;;) {
        Socket client = accept(server, nullptr, nullptr);
        if (client == invalid) break;
        setTimeout(client);
        Request req;
        try {
            auto response = readRequest(client, req, handle);
            sendResponse(client, response, req.method == "HEAD");
            if (req.method == "POST") {
                std::cout << "  HTTP " << response.status << " " << reason(response.status)
                          << "\n  " << response.body << std::endl;
            }
        } catch (const std::exception&) {
            sendResponse(client, error(500, "Ошибка обработки запроса."), false);
        }
        closeSocket(client);
    }
    closeSocket(server);
    return 1;
}
} // namespace detail

inline int serve(std::uint16_t port, detail::Handler handle) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        std::cerr << "Не удалось запустить WinSock.\n";
        return 1;
    }
#else
    std::signal(SIGPIPE, SIG_IGN);
#endif
    int status = detail::listenLocal(port, handle);
#ifdef _WIN32
    WSACleanup();
#endif
    return status;
}
} // namespace http

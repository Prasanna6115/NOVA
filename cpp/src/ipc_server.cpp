#include "nova/ipc_server.hpp"

#include <iostream>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketHandle = SOCKET;
static constexpr SocketHandle kInvalidSocket = INVALID_SOCKET;
static void close_socket(SocketHandle socket) { closesocket(socket); }
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketHandle = int;
static constexpr SocketHandle kInvalidSocket = -1;
static void close_socket(SocketHandle socket) { close(socket); }
#endif

namespace nova {
namespace {

bool send_all(SocketHandle socket, const std::string& data) {
    std::size_t sent = 0;
    while (sent < data.size()) {
#ifdef _WIN32
        const int count = send(socket, data.data() + sent, static_cast<int>(data.size() - sent), 0);
#else
        const auto count = send(socket, data.data() + sent, data.size() - sent, 0);
#endif
        if (count <= 0) return false;
        sent += static_cast<std::size_t>(count);
    }
    return true;
}

bool serve_client(SocketHandle client, AgentCore& core) {
    std::string pending;
    char buffer[4096];
    constexpr std::size_t kMaxMessageBytes = 65536;
    while (true) {
#ifdef _WIN32
        const int count = recv(client, buffer, sizeof(buffer), 0);
#else
        const auto count = recv(client, buffer, sizeof(buffer), 0);
#endif
        if (count <= 0) return true;
        pending.append(buffer, static_cast<std::size_t>(count));
        if (pending.size() > kMaxMessageBytes && pending.find('\n') == std::string::npos) {
            send_all(client, "{\"type\":\"error\",\"status\":\"message_too_large\"}\n");
            return false;
        }
        std::size_t newline = 0;
        while ((newline = pending.find('\n')) != std::string::npos) {
            std::string line = pending.substr(0, newline);
            pending.erase(0, newline + 1);
            if (line.size() > kMaxMessageBytes) {
                send_all(client, "{\"type\":\"error\",\"status\":\"message_too_large\"}\n");
                return false;
            }
            if (line.empty()) continue;
            const auto response = core.handle_line(line) + "\n";
            if (!send_all(client, response)) return false;
        }
    }
}

}  // namespace

int run_ipc_server(std::uint16_t port, AgentCore& core, bool once) {
#ifdef _WIN32
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        std::cerr << "Could not initialize Winsock.\n";
        return 1;
    }
#endif
    const SocketHandle server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == kInvalidSocket) {
        std::cerr << "Could not create local IPC socket.\n";
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    int reuse = 1;
#ifdef _WIN32
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));
#else
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 || listen(server, 4) != 0) {
        std::cerr << "Could not bind local IPC server to 127.0.0.1:" << port << ".\n";
        close_socket(server);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    bool first = true;
    do {
        const SocketHandle client = accept(server, nullptr, nullptr);
        if (client == kInvalidSocket) break;
        serve_client(client, core);
        close_socket(client);
        first = false;
    } while (!once || first);
    close_socket(server);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

}  // namespace nova


#include <iostream>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")
using socket_t = SOCKET;
constexpr socket_t BAD_SOCKET = INVALID_SOCKET;
void close_socket(socket_t s) { closesocket(s); }
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
using socket_t = int;
constexpr socket_t BAD_SOCKET = -1;
void close_socket(socket_t s) { close(s); }
#endif

constexpr unsigned short PORT = 54000;
constexpr const char* SERVER_IP = "127.0.0.1";

int main() {
#ifdef _WIN32
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }
#endif
    socket_t client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (client == BAD_SOCKET) {
        std::cerr << "socket() failed\n";
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    if (inet_pton(AF_INET, SERVER_IP, &address.sin_addr) != 1) {
        std::cerr << "Invalid server IP address\n";
        close_socket(client);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    std::cout << "Connecting to " << SERVER_IP << ':' << PORT << "...\n";
    if (connect(client, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        std::cerr << "connect() failed. Start the server first.\n";
        close_socket(client);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    const std::string message = "Hello, TCP server!";
    int sent = static_cast<int>(send(client, message.c_str(),
                                     static_cast<int>(message.size()), 0));
    if (sent != static_cast<int>(message.size())) {
        std::cerr << "send() failed or incomplete\n";
        close_socket(client);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    std::cout << "Sent: " << message << '\n';

    char buffer[1024]{};
    int received = static_cast<int>(recv(client, buffer, sizeof(buffer) - 1, 0));
    if (received > 0)
        std::cout << "Server response: " << std::string(buffer, received) << '\n';
    else
        std::cerr << "recv() failed or connection closed\n";

    close_socket(client);
#ifdef _WIN32
    WSACleanup();
#endif
    std::cout << "Connection closed\n";
    return received > 0 ? 0 : 1;
}

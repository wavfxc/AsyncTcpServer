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
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
using socket_t = int;
constexpr socket_t BAD_SOCKET = -1;
void close_socket(socket_t s) { close(s); }
#endif

constexpr unsigned short PORT = 54000;
constexpr int BUFFER_SIZE = 1024;

int main() {
#ifdef _WIN32
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }
#endif
    socket_t server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server == BAD_SOCKET) {
        std::cerr << "socket() failed\n";
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0 ||
        listen(server, SOMAXCONN) < 0) {
        std::cerr << "bind() or listen() failed\n";
        close_socket(server);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    std::cout << "TCP server started. Port: " << PORT << '\n';
    std::cout << "Waiting for a client...\n";

    sockaddr_in peer{};
#ifdef _WIN32
    int peerLength = sizeof(peer);
#else
    socklen_t peerLength = sizeof(peer);
#endif
    socket_t client = accept(server, reinterpret_cast<sockaddr*>(&peer), &peerLength);
    if (client == BAD_SOCKET) {
        std::cerr << "accept() failed\n";
        close_socket(server);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    char buffer[BUFFER_SIZE]{};
    int count = static_cast<int>(recv(client, buffer, BUFFER_SIZE - 1, 0));
    if (count > 0) {
        std::string message(buffer, count);
        std::cout << "Client connected: " << inet_ntoa(peer.sin_addr) << '\n';
        std::cout << "Received: " << message << '\n';
        std::string response = "Echo: " + message;
        int sent = static_cast<int>(send(client, response.c_str(),
                                         static_cast<int>(response.size()), 0));
        if (sent == static_cast<int>(response.size()))
            std::cout << "Response sent: " << response << '\n';
        else
            std::cerr << "send() failed or incomplete\n";
    } else {
        std::cerr << "recv() failed or connection closed\n";
    }

    close_socket(client);
    close_socket(server);
#ifdef _WIN32
    WSACleanup();
#endif
    std::cout << "Server stopped\n";
    return 0;
}

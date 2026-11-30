// client.cpp — тестовый TCP-клиент для Windows
// Сборка: cl /EHsc /std:c++17 client.cpp ws2_32.lib

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>

#pragma comment(lib, "Ws2_32.lib")

int main() {
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&address),
                sizeof(address)) == SOCKET_ERROR) {
        std::cerr << "Connection failed: " << WSAGetLastError() << "\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    std::cout << "Connected. Enter text (exit to quit).\n";
    std::string line;
    char buffer[2048];

    while (std::getline(std::cin, line)) {
        if (line == "exit") break;
        if (send(sock, line.c_str(), static_cast<int>(line.size()), 0)
            == SOCKET_ERROR) {
            std::cerr << "Send failed\n";
            break;
        }

        int received = recv(sock, buffer, sizeof(buffer), 0);
        if (received <= 0) {
            std::cout << "Server disconnected\n";
            break;
        }
        std::cout << "Server: " << std::string(buffer, received) << "\n";
    }

    shutdown(sock, SD_BOTH);
    closesocket(sock);
    WSACleanup();
    return 0;
}

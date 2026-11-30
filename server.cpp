// server.cpp — асинхронный TCP Echo-сервер для Windows (Winsock)
// Сборка в Developer Command Prompt for Visual Studio:
// cl /EHsc /std:c++17 server.cpp ws2_32.lib

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <unordered_map>

#pragma comment(lib, "Ws2_32.lib")

struct Client {
    std::string outgoing;
};

int main() {
    WSADATA wsaData{};
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }

    SOCKET listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        std::cerr << "socket failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(54000);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(listenSocket, reinterpret_cast<sockaddr*>(&serverAddress),
             sizeof(serverAddress)) == SOCKET_ERROR ||
        listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "bind/listen failed: " << WSAGetLastError() << "\n";
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    u_long nonBlocking = 1;
    if (ioctlsocket(listenSocket, FIONBIO, &nonBlocking) == SOCKET_ERROR) {
        std::cerr << "ioctlsocket failed: " << WSAGetLastError() << "\n";
        closesocket(listenSocket);
        WSACleanup();
        return 1;
    }

    std::unordered_map<SOCKET, Client> clients;
    std::cout << "Async TCP server started on port 54000\n";
    std::cout << "Waiting for clients... (Ctrl+C to stop)\n";

    bool running = true;
    while (running) {
        fd_set readSet, writeSet;
        FD_ZERO(&readSet);
        FD_ZERO(&writeSet);

        FD_SET(listenSocket, &readSet);
        for (const auto& entry : clients) {
            FD_SET(entry.first, &readSet);
            if (!entry.second.outgoing.empty())
                FD_SET(entry.first, &writeSet);
        }

        timeval timeout{};
        timeout.tv_sec = 0;
        timeout.tv_usec = 200000;

        int ready = select(0, &readSet, &writeSet, nullptr, &timeout);
        if (ready == SOCKET_ERROR) {
            std::cerr << "select failed: " << WSAGetLastError() << "\n";
            break;
        }
        if (ready == 0) continue;

        if (FD_ISSET(listenSocket, &readSet)) {
            while (true) {
                sockaddr_in clientAddress{};
                int addressLength = sizeof(clientAddress);
                SOCKET clientSocket = accept(
                    listenSocket,
                    reinterpret_cast<sockaddr*>(&clientAddress),
                    &addressLength
                );

                if (clientSocket == INVALID_SOCKET) {
                    int error = WSAGetLastError();
                    if (error != WSAEWOULDBLOCK)
                        std::cerr << "accept error: " << error << "\n";
                    break;
                }

                if (ioctlsocket(clientSocket, FIONBIO, &nonBlocking) == SOCKET_ERROR) {
                    closesocket(clientSocket);
                    continue;
                }

                clients.emplace(clientSocket, Client{});
                char ip[INET_ADDRSTRLEN]{};
                inet_ntop(AF_INET, &clientAddress.sin_addr, ip, sizeof(ip));
                std::cout << "Client connected: " << ip
                          << ":" << ntohs(clientAddress.sin_port) << "\n";
            }
        }

        for (auto it = clients.begin(); it != clients.end(); ) {
            SOCKET clientSocket = it->first;
            Client& client = it->second;
            bool removeClient = false;

            if (FD_ISSET(clientSocket, &readSet)) {
                char buffer[1024];
                int received = recv(clientSocket, buffer, sizeof(buffer), 0);

                if (received == 0) {
                    std::cout << "Client disconnected normally\n";
                    removeClient = true;
                } else if (received == SOCKET_ERROR) {
                    int error = WSAGetLastError();
                    if (error != WSAEWOULDBLOCK) {
                        std::cout << "Client connection lost (error "
                                  << error << ")\n";
                        removeClient = true;
                    }
                } else {
                    std::string message(buffer, received);
                    std::transform(message.begin(), message.end(), message.begin(),
                        [](unsigned char ch) {
                            return static_cast<char>(std::toupper(ch));
                        });
                    client.outgoing += message;
                    std::cout << "Received " << received << " bytes\n";
                }
            }

            if (!removeClient && FD_ISSET(clientSocket, &writeSet)
                && !client.outgoing.empty()) {
                int sent = send(clientSocket, client.outgoing.data(),
                                static_cast<int>(client.outgoing.size()), 0);
                if (sent == SOCKET_ERROR) {
                    int error = WSAGetLastError();
                    if (error != WSAEWOULDBLOCK) {
                        std::cout << "Send failed; removing client\n";
                        removeClient = true;
                    }
                } else if (sent > 0) {
                    client.outgoing.erase(0, sent);
                }
            }

            if (removeClient) {
                closesocket(clientSocket);
                it = clients.erase(it);
            } else {
                ++it;
            }
        }
    }

    for (const auto& entry : clients) closesocket(entry.first);
    closesocket(listenSocket);
    WSACleanup();
    return 0;
}

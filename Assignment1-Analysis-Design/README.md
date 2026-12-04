# Assignment 1 — Анализ и проектирование TCP

Учебное клиент-серверное приложение на C++ с Winsock2. Сервер принимает одно сообщение и возвращает его с префиксом `Echo: `.

## Сборка в Windows (Developer Command Prompt)
```bat
cl /EHsc /std:c++17 src\server.cpp /Fe:server.exe Ws2_32.lib
cl /EHsc /std:c++17 src\client.cpp /Fe:client.exe Ws2_32.lib
```

## Запуск
1. В первом окне CMD: `server.exe`
2. Во втором окне CMD: `client.exe`

Адрес сервера: `127.0.0.1`, TCP-порт: `54000`.
Ожидаемый ответ: `Echo: Hello, TCP server!`.

Вызовы API: WSAStartup, socket, bind, listen, accept, connect, send, recv, closesocket, WSACleanup.

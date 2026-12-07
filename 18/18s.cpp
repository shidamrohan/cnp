/*
================================================================================
PRACTICAL 18: TCP MULTITHREADED FULL-DUPLEX CHAT + WIRESHARK
================================================================================
AIM:
  Write a program using TCP Berkeley socket primitives for wired/wireless
  network for multithreaded chat, and demonstrate packet traces using
  Wireshark in peer-to-peer mode.

THEORY:
  In a single-threaded chat, one peer blocks waiting for keyboard input while
  the other waits to receive. Using two threads enables simultaneous,
  full-duplex communication:
  - Receiver Thread (Win32 CreateThread): Continuously calls recv() to print
    incoming messages immediately.
  - Main Thread: Continuously reads user input via getline() and calls send().
  - TCP ensures reliable, in-order delivery of chat messages.

SETUP:
  - Compiler: MinGW g++ with Winsock (-lws2_32). Uses native Windows CreateThread
    (no -pthread flag required).
  - Peer-to-Peer Mode:
      * Single PC (Loopback): Server uses .\18s.exe server; client uses .\18s.exe client
      * Two PCs (LAN/Wi-Fi): Client passes Server's IP: .\18s.exe client 192.168.1.10
  - Wireshark Display Filter: tcp.port == 5009

HOW TO RUN:
  1. Compile:
       g++ 18s.cpp -o 18s.exe -lws2_32
  2. Start Wireshark capture with filter: tcp.port == 5009
  3. Terminal 1 (Server):
       .\18s.exe server
  4. Terminal 2 (Client):
       .\18s.exe client                (or .\18s.exe client 192.168.1.10)
  5. Type messages in BOTH terminals in any order to prove multithreading.
  6. Type "exit" to end chat (press Enter in the other terminal if waiting).
  7. In Wireshark: Right-click any packet -> Follow -> TCP Stream.
================================================================================
*/

#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5009;
volatile bool running = true;

DWORD WINAPI recvThread(LPVOID param) {
    SOCKET sock = *(SOCKET*)param;
    char buf[1024];
    string pending;
    while (running) {
        int n = recv(sock, buf, sizeof(buf), 0);
        if (n <= 0) {
            if (running) cout << "\nPeer disconnected. Press Enter to exit.\n";
            running = false;
            break;
        }
        pending.append(buf, n);
        size_t pos;
        while ((pos = pending.find('\n')) != string::npos) {
            string msg = pending.substr(0, pos);
            pending.erase(0, pos + 1);
            if (msg == "exit") {
                cout << "\nPeer ended chat. Press Enter to exit.\n";
                running = false;
                return 0;
            }
            cout << "\nPeer: " << msg << "\nYou: " << flush;
        }
    }
    return 0;
}

void startChat(SOCKET sock) {
    cout << "TCP Chat started! Type 'exit' to quit.\n";
    HANDLE hThread = CreateThread(NULL, 0, recvThread, &sock, 0, NULL);

    string msg;
    while (running) {
        cout << "You: ";
        if (!getline(cin, msg) || !running) break;
        if (msg.empty()) continue;
        string pkt = msg + "\n";
        if (send(sock, pkt.c_str(), (int)pkt.size(), 0) <= 0) break;
        if (msg == "exit") break;
    }

    running = false;
    shutdown(sock, SD_BOTH);
    if (hThread) {
        WaitForSingleObject(hThread, INFINITE);
        CloseHandle(hThread);
    }
    cout << "Chat ended.\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n  18s.exe server\n  18s.exe client [serverIP]\n";
        return 1;
    }

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);

    string mode = argv[1];
    if (mode == "server") {
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR ||
            listen(sock, 1) == SOCKET_ERROR) {
            cout << "Bind/Listen failed\n";
            return 1;
        }
        cout << "Waiting for client on TCP port " << PORT << "...\n";
        SOCKET client = accept(sock, NULL, NULL);
        if (client != INVALID_SOCKET) {
            cout << "Client connected!\n";
            startChat(client);
            closesocket(client);
        }
    } else if (mode == "client") {
        const char* ip = (argc >= 3) ? argv[2] : "127.0.0.1";
        addr.sin_addr.s_addr = inet_addr(ip);
        if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            cout << "Connection failed to " << ip << "\n";
            return 1;
        }
        cout << "Connected to server!\n";
        startChat(sock);
    } else {
        cout << "Invalid mode\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}

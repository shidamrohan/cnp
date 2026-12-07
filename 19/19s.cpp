/*
================================================================================
PRACTICAL 19: UDP MULTITHREADED FULL-DUPLEX CHAT + WIRESHARK
================================================================================
AIM:
  Write a program using UDP Berkeley socket primitives for wired/wireless
  network for multithreaded chat, and demonstrate packet traces using
  Wireshark in peer-to-peer mode.

THEORY:
  UDP is connectionless (no listen/accept/connect handshake). Both peers are
  symmetric: each binds a local UDP port and sends datagrams directly to the
  peer's IP and port using sendto() and recvfrom().
  - Receiver Thread (Win32 CreateThread): Calls recvfrom() with a 500ms timeout
    so it can cleanly exit when `running` becomes false.
  - Main Thread: Reads user input and calls sendto().

SETUP:
  - Compiler: MinGW g++ with Winsock (-lws2_32). Uses native Windows CreateThread
    (no -pthread flag required).
  - Peer-to-Peer Mode:
      * Single PC (Loopback): Peer 1 uses ports 5010->5011, Peer 2 uses 5011->5010.
      * Two PCs (LAN/Wi-Fi): Pass the other PC's IP as 3rd argument.
  - Wireshark Display Filter: udp.port == 5010 || udp.port == 5011

HOW TO RUN:
  1. Compile:
       g++ 19s.cpp -o 19s.exe -lws2_32
  2. Start Wireshark capture with filter: udp.port == 5010 || udp.port == 5011
  3. Terminal 1 (Peer 1):
       .\19s.exe 5010 5011             (or .\19s.exe 5010 5011 192.168.1.20)
  4. Terminal 2 (Peer 2):
       .\19s.exe 5011 5010             (or .\19s.exe 5011 5010 192.168.1.10)
  5. Send messages simultaneously from both terminals; type "exit" to quit.
  6. In Wireshark: Right-click any datagram -> Follow -> UDP Stream.
================================================================================
*/

#include <iostream>
#include <string>
#include <cstdlib>
#include <winsock2.h>
using namespace std;

volatile bool running = true;

DWORD WINAPI recvThread(LPVOID param) {
    SOCKET sock = *(SOCKET*)param;
    char buf[4096];
    while (running) {
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, NULL, NULL);
        if (n == SOCKET_ERROR) {
            if (WSAGetLastError() == WSAETIMEDOUT) continue;
            break;
        }
        buf[n] = '\0';
        string msg(buf);
        if (msg == "exit") {
            cout << "\nPeer ended chat. Press Enter to exit.\n";
            running = false;
            break;
        }
        cout << "\nPeer: " << msg << "\nYou: " << flush;
    }
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "Usage:\n  19s.exe <localPort> <peerPort> [peerIP]\n";
        return 1;
    }

    int localPort = atoi(argv[1]), peerPort = atoi(argv[2]);
    const char* peerIP = (argc >= 4) ? argv[3] : "127.0.0.1";

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in local = {};
    local.sin_family = AF_INET;
    local.sin_port = htons(localPort);
    local.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&local, sizeof(local)) == SOCKET_ERROR) {
        cout << "Bind failed on port " << localPort << "\n";
        return 1;
    }

    DWORD timeout = 500;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

    sockaddr_in peer = {};
    peer.sin_family = AF_INET;
    peer.sin_port = htons(peerPort);
    peer.sin_addr.s_addr = inet_addr(peerIP);

    cout << "UDP Chat started (Local:" << localPort << " -> " << peerIP << ":" << peerPort << ")\n";
    cout << "Type 'exit' to quit.\n";

    HANDLE hThread = CreateThread(NULL, 0, recvThread, &sock, 0, NULL);

    string msg;
    while (running) {
        cout << "You: ";
        if (!getline(cin, msg) || !running) break;
        if (msg.empty()) continue;
        sendto(sock, msg.c_str(), (int)msg.size(), 0, (sockaddr*)&peer, sizeof(peer));
        if (msg == "exit") break;
    }

    running = false;
    if (hThread) {
        WaitForSingleObject(hThread, INFINITE);
        CloseHandle(hThread);
    }
    closesocket(sock);
    WSACleanup();
    cout << "Chat ended.\n";
    return 0;
}

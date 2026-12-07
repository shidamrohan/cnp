/*
================================================================================
PRACTICAL 10: TCP BERKELEY SOCKETS (HELLO & FILE TRANSFER) + WIRESHARK
================================================================================
AIM:
  Write a program using TCP Berkeley socket primitives for wired/wireless
  network for:
    a. Say Hello to each other
    b. File transfer
  Demonstrate packet traces using Wireshark in peer-to-peer mode.

THEORY:
  TCP (Transmission Control Protocol) is a connection-oriented, reliable,
  byte-stream transport protocol using Berkeley socket primitives:
  - Server: socket() -> bind() -> listen() -> accept() -> recv()/send() -> closesocket()
  - Client: socket() -> connect() -> send()/recv() -> shutdown() -> closesocket()
  - Connection setup uses the 3-way handshake (SYN, SYN-ACK, ACK) and
    teardown uses FIN-ACK packets visible in Wireshark.

SETUP:
  - Compiler: MinGW g++ with Winsock (-lws2_32).
  - Create sample file:
      "Hello, TCP file transfer!" | Set-Content sample.txt
  - Peer-to-Peer Mode:
      * Single PC (Loopback): Server binds INADDR_ANY; client uses 127.0.0.1.
      * Two PCs (Wired/Wireless): Run server on PC-1, pass PC-1's IP to client
        on PC-2 (e.g., .\10s.exe hello 192.168.1.10).
  - Wireshark Display Filter: tcp.port == 5005

HOW TO RUN:
  1. Compile:
       g++ 10s.cpp -o 10s.exe -lws2_32
  2. Start Wireshark capture with filter: tcp.port == 5005
  3. Terminal 1 (Server):
       .\10s.exe server
  4. Terminal 2 (Client):
       Part A (Hello):
         .\10s.exe hello
         (or 2 PCs: .\10s.exe hello 192.168.1.10)
       Part B (File Transfer):
         .\10s.exe file sample.txt
         (or 2 PCs: .\10s.exe file sample.txt 192.168.1.10)
  5. Verify file integrity:
       (Get-FileHash sample.txt).Hash -eq (Get-FileHash received_file.txt).Hash
  6. In Wireshark: Observe SYN, SYN-ACK, ACK, PSH-ACK data, FIN-ACK.
     Right-click a packet -> Follow -> TCP Stream.
================================================================================
*/

#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5005;

bool sendAll(SOCKET s, const char* data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

string recvAll(SOCKET s) {
    char buf[1024];
    string out;
    int n;
    while ((n = recv(s, buf, sizeof(buf), 0)) > 0) out.append(buf, n);
    return out;
}

void runServer(SOCKET sock) {
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR ||
        listen(sock, 5) == SOCKET_ERROR) {
        cout << "Bind/Listen failed\n";
        return;
    }
    cout << "TCP Server listening on port " << PORT << "...\n";

    while (true) {
        SOCKET client = accept(sock, NULL, NULL);
        if (client == INVALID_SOCKET) break;

        char mode;
        string reply = "Invalid request";
        if (recv(client, &mode, 1, 0) == 1) {
            if (mode == 'H') {
                cout << "Client: " << recvAll(client) << "\n";
                reply = "Hello from Server!";
            } else if (mode == 'F') {
                ofstream file("received_file.txt", ios::binary);
                char buf[1024];
                int n;
                long long total = 0;
                while ((n = recv(client, buf, sizeof(buf), 0)) > 0) {
                    file.write(buf, n);
                    total += n;
                }
                file.close();
                cout << "Received file (" << total << " bytes) -> received_file.txt\n";
                reply = "File received successfully";
            }
        }
        sendAll(client, reply.c_str(), (int)reply.size());
        shutdown(client, SD_SEND);
        closesocket(client);
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n  10s.exe server\n  10s.exe hello [serverIP]\n  10s.exe file <filename> [serverIP]\n";
        return 1;
    }

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);

    string mode = argv[1];
    if (mode == "server") {
        runServer(sock);
    } else if (mode == "hello" || (mode == "file" && argc >= 3)) {
        const char* ip = (mode == "hello") ? (argc >= 3 ? argv[2] : "127.0.0.1")
                                           : (argc >= 4 ? argv[3] : "127.0.0.1");
        sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(PORT);
        addr.sin_addr.s_addr = inet_addr(ip);

        if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            cout << "Connection failed to " << ip << "\n";
            return 1;
        }

        if (mode == "hello") {
            string msg = "HHello from Client!";
            sendAll(sock, msg.c_str(), (int)msg.size());
            cout << "Client: Hello from Client!\n";
        } else {
            ifstream file(argv[2], ios::binary);
            if (!file) { cout << "File not found\n"; return 1; }
            sendAll(sock, "F", 1);
            char buf[1024];
            long long total = 0;
            while (file.read(buf, sizeof(buf)) || file.gcount() > 0) {
                int n = (int)file.gcount();
                if (!sendAll(sock, buf, n)) break;
                total += n;
            }
            cout << "Sent " << total << " bytes.\n";
        }
        shutdown(sock, SD_SEND);
        cout << "Server: " << recvAll(sock) << "\n";
    } else {
        cout << "Invalid command\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}

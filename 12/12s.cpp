/*
================================================================================
PRACTICAL 12: TCP BERKELEY SOCKETS AUDIO & VIDEO FILE TRANSFER + WIRESHARK
================================================================================
AIM:
  Write a program using TCP Berkeley socket primitives for wired/wireless
  network for:
    a. Audio file transfer
    b. Video file transfer
  Demonstrate packet traces using Wireshark in peer-to-peer mode.

THEORY:
  Audio (.mp3) and Video (.mp4) files are binary files. Opening them in
  binary mode (ios::binary) avoids newline translation or premature EOF on
  0x1A bytes. TCP guarantees ordered, lossless delivery of all bytes.
  - Sender sends 1-byte type tag ('A' or 'V'), streams file chunks, and calls
    shutdown(SD_SEND) to signal EOF without closing the receive channel.
  - Receiver saves as received_audio.mp3 or received_video.mp4 and replies 'Y'.

SETUP:
  - Compiler: MinGW g++ with Winsock (-lws2_32).
  - Place audio.mp3 and video.mp4 in this folder (or create test files):
      [IO.File]::WriteAllBytes("audio.mp3", [byte[]](1..5000 | ForEach-Object { $_ % 256 }))
      [IO.File]::WriteAllBytes("video.mp4", [byte[]](1..10000 | ForEach-Object { $_ % 256 }))
  - Peer-to-Peer Mode: Server binds INADDR_ANY; client defaults to 127.0.0.1
    or accepts optional [serverIP] as 3rd argument.
  - Wireshark Display Filter: tcp.port == 5007

HOW TO RUN:
  1. Compile:
       g++ 12s.cpp -o 12s.exe -lws2_32
  2. Start Wireshark capture with filter: tcp.port == 5007
  3. Terminal 1 (Receiver):
       .\12s.exe recv
  4. Terminal 2 (Sender):
       .\12s.exe audio audio.mp3
       .\12s.exe video video.mp4
     Two PCs example:
       .\12s.exe audio audio.mp3 192.168.1.10
  5. Verify hashes match:
       (Get-FileHash audio.mp3).Hash -eq (Get-FileHash received_audio.mp3).Hash
       (Get-FileHash video.mp4).Hash -eq (Get-FileHash received_video.mp4).Hash
  6. In Wireshark: Right-click packet -> Follow -> TCP Stream -> Hex Dump.
================================================================================
*/

#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5007, BUF = 4096;

bool sendAll(SOCKET s, const char* data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

void runReceiver(SOCKET sock) {
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR ||
        listen(sock, 5) == SOCKET_ERROR) {
        cout << "Bind/Listen failed\n";
        return;
    }
    cout << "Media Receiver listening on TCP port " << PORT << "...\n";

    while (true) {
        SOCKET client = accept(sock, NULL, NULL);
        if (client == INVALID_SOCKET) break;

        char type;
        if (recv(client, &type, 1, 0) == 1 && (type == 'A' || type == 'V')) {
            string out = (type == 'A') ? "received_audio.mp3" : "received_video.mp4";
            ofstream file(out, ios::binary);
            char buf[BUF];
            int n;
            long long total = 0;
            while ((n = recv(client, buf, BUF, 0)) > 0) {
                file.write(buf, n);
                total += n;
            }
            file.close();
            cout << "Saved " << out << " (" << total << " bytes)\n";
            sendAll(client, "Y", 1);
        }
        closesocket(client);
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n  12s.exe recv\n  12s.exe audio <file> [ip]\n  12s.exe video <file> [ip]\n";
        return 1;
    }

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);

    string mode = argv[1];
    if (mode == "recv") {
        runReceiver(sock);
    } else if ((mode == "audio" || mode == "video") && argc >= 3) {
        const char* ip = (argc >= 4) ? argv[3] : "127.0.0.1";
        ifstream file(argv[2], ios::binary);
        if (!file) { cout << "File not found\n"; return 1; }

        sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(PORT);
        addr.sin_addr.s_addr = inet_addr(ip);

        if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            cout << "Connection failed to " << ip << "\n";
            return 1;
        }

        char type = (mode == "audio") ? 'A' : 'V';
        sendAll(sock, &type, 1);

        char buf[BUF];
        long long total = 0;
        while (file.read(buf, BUF) || file.gcount() > 0) {
            int n = (int)file.gcount();
            if (!sendAll(sock, buf, n)) { cout << "Send failed\n"; return 1; }
            total += n;
        }
        shutdown(sock, SD_SEND);
        cout << "Sent " << total << " bytes.\n";

        char ack = 0;
        if (recv(sock, &ack, 1, 0) == 1 && ack == 'Y')
            cout << "Receiver confirmed file transfer!\n";
    } else {
        cout << "Invalid command\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}

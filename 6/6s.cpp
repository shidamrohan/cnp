/*
================================================================================
PRACTICAL 6: GO-BACK-N SLIDING WINDOW PROTOCOL + WIRESHARK
================================================================================
AIM:
  Write a program to simulate Go-Back-N of Sliding Window Protocol in
  peer-to-peer mode and demonstrate packet traces using Wireshark.

THEORY:
  Go-Back-N ARQ allows the sender to transmit up to W (Window = 4) frames
  without waiting for individual ACKs (3-bit seq numbers 0..7, W <= 2^3 - 1).
  - Receiver only accepts frames strictly in order (`seq == expected`).
    Any out-of-order frame is discarded and receiver sends a cumulative ACK
    for the last correctly received frame.
  - On timeout, the sender "goes back" to `base` and retransmits all
    unacknowledged frames in the window.

SETUP:
  - Compiler: MinGW g++ with Winsock (-lws2_32).
  - Peer-to-Peer Mode: Receiver binds INADDR_ANY; sender defaults to 127.0.0.1
    or accepts an optional peer IP address.
  - Wireshark Display Filter: udp.port == 5003

HOW TO RUN:
  1. Compile:
       g++ 6s.cpp -o 6s.exe -lws2_32
  2. Open Wireshark -> Start capture with filter: udp.port == 5003
  3. Terminal 1 (Receiver):
       .\6s.exe recv
  4. Terminal 2 (Sender):
       .\6s.exe send ABCDEFGH -1       (Normal transmission, no loss)
       .\6s.exe send ABCDEFGH 2        (Simulate Frame 2 loss -> Go-Back-2!)
     Two PCs: .\6s.exe send ABCDEFGH 2 192.168.1.10
  5. Note: Restart receiver before starting a new test.
================================================================================
*/

#include <iostream>
#include <string>
#include <cstdlib>
#include <winsock2.h>
using namespace std;

const int PORT = 5003, WINDOW = 4, MOD = 8;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n  6s.exe recv\n  6s.exe send <text> [lostIndex] [peerIP]\n";
        return 1;
    }

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);

    string mode = argv[1];
    if (mode == "recv") {
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
            cout << "Bind failed\n";
            return 1;
        }
        int expected = 0, lastAck = -1;
        string received;
        cout << "Go-Back-N Receiver waiting on UDP port " << PORT << "...\n";

        while (true) {
            char buf[64];
            sockaddr_in sender = {};
            int len = sizeof(sender);
            int n = recvfrom(sock, buf, sizeof(buf), 0, (sockaddr*)&sender, &len);
            if (n <= 0) break;

            string f(buf, n);
            if (f.size() != 8 || f.substr(0, 5) != "DATA ") continue;
            int seq = f[5] - '0';
            char ch = f[7];

            cout << "\nReceived Frame " << seq << ": " << ch << "\n";
            if (seq == expected) {
                received += ch;
                lastAck = seq;
                expected = (expected + 1) % MOD;
                cout << "Accepted! Data: " << received << "\n";
            } else {
                cout << "Out-of-order discarded (expected " << expected << ")\n";
            }
            if (lastAck != -1) {
                string ack = "ACK " + to_string(lastAck);
                sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&sender, len);
                cout << "Sent: " << ack << "\n";
            }
        }
    } else if (mode == "send" && argc >= 3) {
        string data = argv[2];
        int total = (int)data.size();
        int lost = (argc >= 4) ? atoi(argv[3]) : -1;
        const char* ip = (argc >= 5) ? argv[4] : "127.0.0.1";
        addr.sin_addr.s_addr = inet_addr(ip);

        DWORD timeout = 2000;
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

        int base = 0, next = 0, retries = 0;
        bool droppedOnce = false;

        while (base < total) {
            while (next < base + WINDOW && next < total) {
                int seq = next % MOD;
                if (next == lost && !droppedOnce) {
                    cout << "Frame " << seq << " (" << data[next] << ") intentionally lost!\n";
                    droppedOnce = true;
                } else {
                    string f = "DATA " + to_string(seq) + " " + data[next];
                    cout << "Sending Frame " << seq << ": " << data[next] << "\n";
                    sendto(sock, f.c_str(), (int)f.size(), 0, (sockaddr*)&addr, sizeof(addr));
                }
                next++;
            }

            char buf[32];
            int n = recvfrom(sock, buf, sizeof(buf), 0, NULL, NULL);
            if (n > 0) {
                string ack(buf, n);
                if (ack.size() == 5 && ack.substr(0, 4) == "ACK ") {
                    int ackNum = ack[4] - '0';
                    int advance = (ackNum - base % MOD + MOD) % MOD + 1;
                    if (advance <= next - base) {
                        base += advance;
                        retries = 0;
                        cout << "Got " << ack << " -> Window base = " << base << "\n";
                    }
                }
            } else {
                cout << "\nTimeout! Going back to frame " << (base % MOD) << "\n";
                if (++retries >= 3) { cout << "Retry limit reached!\n"; return 1; }
                next = base;
            }
        }
        cout << "\nAll frames sent successfully!\n";
    } else {
        cout << "Invalid command\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}

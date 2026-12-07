/*
================================================================================
PRACTICAL 5: ONE-BIT SLIDING WINDOW PROTOCOL (STOP-AND-WAIT ARQ) + WIRESHARK
================================================================================
AIM:
  Write a program to simulate One-Bit ARQ of Sliding Window Protocol in
  peer-to-peer mode and demonstrate packet traces using Wireshark.

THEORY:
  One-Bit Sliding Window (Stop-and-Wait ARQ) uses a window size of 1 and
  1-bit sequence numbers (0 and 1):
  - Sender transmits 1 frame ("DATA <seq> <char>") and starts a timer.
  - Receiver expects sequence number `expected` (0 or 1).
      * If seq == expected: accepts data, flips expected = 1 - expected, sends ACK.
      * If seq != expected: duplicate frame -> discards data, resends ACK.
  - If ACK is lost or delayed past timeout (2s), sender retransmits the frame.

SETUP:
  - Compiler: MinGW g++ with Winsock (-lws2_32).
  - Peer-to-Peer Mode: Receiver binds INADDR_ANY; sender defaults to 127.0.0.1
    or accepts an optional peer IP address as 3rd argument.
  - Wireshark Display Filter: udp.port == 5002

HOW TO RUN:
  1. Compile:
       g++ 5s.cpp -o 5s.exe -lws2_32
  2. Open Wireshark -> Start capture with filter: udp.port == 5002
  3. Test 1 (Normal):
       Terminal 1: .\5s.exe recv
       Terminal 2: .\5s.exe send ABCD
  4. Test 2 (ACK loss & retransmission):
       Terminal 1: .\5s.exe recv loss       (drops ACK 1 once)
       Terminal 2: .\5s.exe send ABCD
     Two PCs: .\5s.exe send ABCD 192.168.1.10
  5. In Wireshark: Observe DATA 0, ACK 0, DATA 1, timeout, duplicate DATA 1, ACK 1.
================================================================================
*/

#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

const int PORT = 5002;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n  5s.exe recv [loss]\n  5s.exe send <text> [peerIP]\n";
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
        bool loss = (argc >= 3 && string(argv[2]) == "loss");
        int expected = 0;
        string received;
        cout << "One-Bit ARQ Receiver waiting on UDP port " << PORT << "...\n";

        while (true) {
            char buf[64];
            sockaddr_in sender = {};
            int len = sizeof(sender);
            int n = recvfrom(sock, buf, sizeof(buf), 0, (sockaddr*)&sender, &len);
            if (n <= 0) break;

            string f(buf, n); // Format: "DATA <0|1> <char>"
            if (f.size() != 8 || f.substr(0, 5) != "DATA ") continue;
            int seq = f[5] - '0';
            char ch = f[7];

            cout << "\nReceived Frame " << seq << ": " << ch << "\n";
            if (seq == expected) {
                received += ch;
                expected = 1 - expected;
                cout << "Accepted! Data so far: " << received << "\n";
                if (loss && seq == 1) {
                    cout << "Simulating ACK 1 loss...\n";
                    loss = false;
                    continue;
                }
            } else {
                cout << "Duplicate discarded.\n";
            }

            string ack = "ACK " + to_string(seq);
            sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&sender, len);
            cout << "Sent: " << ack << "\n";
        }
    } else if (mode == "send" && argc >= 3) {
        string data = argv[2];
        const char* ip = (argc >= 4) ? argv[3] : "127.0.0.1";
        addr.sin_addr.s_addr = inet_addr(ip);

        DWORD timeout = 2000;
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

        int seq = 0;
        for (char ch : data) {
            string frame = "DATA " + to_string(seq) + " " + ch;
            bool ok = false;
            for (int attempt = 1; attempt <= 3 && !ok; attempt++) {
                cout << "Sending Frame " << seq << ": " << ch << "\n";
                sendto(sock, frame.c_str(), (int)frame.size(), 0, (sockaddr*)&addr, sizeof(addr));

                char buf[32];
                int n = recvfrom(sock, buf, sizeof(buf), 0, NULL, NULL);
                if (n > 0 && string(buf, n) == "ACK " + to_string(seq)) {
                    cout << "Got ACK " << seq << "\n";
                    ok = true;
                } else {
                    cout << "Timeout/Bad ACK, retrying...\n";
                }
            }
            if (!ok) { cout << "Transmission failed!\n"; return 1; }
            seq = 1 - seq;
        }
        cout << "\nAll frames sent successfully!\n";
    } else {
        cout << "Invalid command\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}

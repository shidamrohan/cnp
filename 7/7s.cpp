/*
================================================================================
PRACTICAL 7: SELECTIVE REPEAT SLIDING WINDOW PROTOCOL + WIRESHARK
================================================================================
AIM:
  Write a program to simulate Selective Repeat of Sliding Window Protocol in
  peer-to-peer mode and demonstrate packet traces using Wireshark.

THEORY:
  Selective Repeat ARQ improves efficiency over Go-Back-N by retransmitting
  ONLY the frames that were lost or timed out:
  - Sequence space MOD = 8, Window W = 4 (satisfies W <= MOD / 2).
  - Receiver accepts any frame within its window [base, base + W), buffers
    out-of-order frames, sends an individual ACK for each received frame, and
    delivers consecutive buffered frames to the upper layer.
  - Sender maintains a timer per frame; on timeout, only that frame is resent.

SETUP:
  - Compiler: MinGW g++ with Winsock (-lws2_32).
  - Peer-to-Peer Mode: Receiver binds INADDR_ANY; sender defaults to 127.0.0.1
    or accepts an optional peer IP address.
  - Wireshark Display Filter: udp.port == 5004

HOW TO RUN:
  1. Compile:
       g++ 7s.cpp -o 7s.exe -lws2_32
  2. Open Wireshark -> Start capture with filter: udp.port == 5004
  3. Terminal 1 (Receiver):
       .\7s.exe recv
  4. Terminal 2 (Sender):
       .\7s.exe send ABCDEFGH -1       (Normal transmission)
       .\7s.exe send ABCDEFGH 2        (Frame 2 lost -> only Frame 2 resent)
     Two PCs: .\7s.exe send ABCDEFGH 2 192.168.1.10
  5. Note: Restart receiver before starting a new test.
================================================================================
*/

#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <winsock2.h>
using namespace std;

const int PORT = 5004, WINDOW = 4, MOD = 8, TIMEOUT_MS = 2000;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n  7s.exe recv\n  7s.exe send <text> [lostIndex] [peerIP]\n";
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
        int base = 0;
        bool got[MOD] = {};
        char store[MOD] = {};
        string received;
        cout << "Selective Repeat Receiver waiting on UDP port " << PORT << "...\n";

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
            int dist = (seq - base + MOD) % MOD;
            if (dist < WINDOW && !got[seq]) {
                got[seq] = true;
                store[seq] = ch;
                if (seq != base) cout << "Out-of-order buffered.\n";
                while (got[base]) {
                    received += store[base];
                    got[base] = false;
                    base = (base + 1) % MOD;
                }
                cout << "Delivered Data: " << received << "\n";
            } else {
                cout << "Duplicate/Old frame discarded.\n";
            }

            string ack = "ACK " + to_string(seq);
            sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&sender, len);
            cout << "Sent: " << ack << "\n";
        }
    } else if (mode == "send" && argc >= 3) {
        string data = argv[2];
        int total = (int)data.size();
        int lost = (argc >= 4) ? atoi(argv[3]) : -1;
        const char* ip = (argc >= 5) ? argv[4] : "127.0.0.1";
        addr.sin_addr.s_addr = inet_addr(ip);

        DWORD wait = 100;
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&wait, sizeof(wait));

        vector<bool> acked(total, false);
        vector<int> tries(total, 0);
        vector<DWORD> sentTime(total, 0);
        int base = 0;

        while (base < total) {
            for (int i = base; i < base + WINDOW && i < total; i++) {
                if (acked[i]) continue;
                if (tries[i] > 0 && (GetTickCount() - sentTime[i] < TIMEOUT_MS)) continue;
                if (tries[i] >= 3) { cout << "Retry limit reached!\n"; return 1; }

                tries[i]++;
                sentTime[i] = GetTickCount();
                int seq = i % MOD;

                if (i == lost && tries[i] == 1) {
                    cout << "Frame " << seq << " (" << data[i] << ") intentionally lost!\n";
                    continue;
                }
                cout << (tries[i] == 1 ? "Sending Frame " : "Retransmitting Frame ")
                     << seq << ": " << data[i] << "\n";
                string f = "DATA " + to_string(seq) + " " + data[i];
                sendto(sock, f.c_str(), (int)f.size(), 0, (sockaddr*)&addr, sizeof(addr));
            }

            char buf[32];
            int n = recvfrom(sock, buf, sizeof(buf), 0, NULL, NULL);
            if (n > 0) {
                string ack(buf, n);
                if (ack.size() == 5 && ack.substr(0, 4) == "ACK ") {
                    int seq = ack[4] - '0';
                    cout << "Got " << ack << "\n";
                    for (int i = base; i < base + WINDOW && i < total; i++) {
                        if (i % MOD == seq && tries[i] > 0) { acked[i] = true; break; }
                    }
                    while (base < total && acked[base]) base++;
                }
            }
        }
        cout << "\nAll frames sent selectively and acknowledged!\n";
    } else {
        cout << "Invalid command\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}

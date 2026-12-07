/*
================================================================================
PRACTICAL 3: HAMMING CODE (7/8-BIT ASCII) + WIRESHARK (PEER-TO-PEER)
================================================================================
AIM:
  Write a program for error detection and correction for 7/8-bit ASCII codes
  using Hamming Code, and demonstrate packet traces using Wireshark in
  peer-to-peer mode.

THEORY:
  Hamming Code is a forward error-correcting code that detects up to 2-bit
  errors and corrects any single-bit error using redundant parity bits placed
  at power-of-2 positions (1, 2, 4, 8, ...).
  - Number of parity bits r satisfies: 2^r >= m + r + 1.
  - For 7-bit ASCII (m = 7): r = 4 parity bits -> total 11 bits (2^4 = 16 >= 12).
  - For 8-bit ASCII (m = 8): r = 4 parity bits -> total 12 bits (2^4 = 16 >= 13).
  - Even parity is computed for each parity bit p over positions i where (i & p).
  - At the receiver, the binary syndrome (p8 p4 p2 p1) gives the exact 1-based
    position of the corrupted bit (0 means no error).

SETUP:
  - Compiler: MinGW g++ with Winsock library (-lws2_32).
  - Peer-to-Peer Mode:
      * Single PC (Loopback): Use 127.0.0.1 (capture on "Adapter for loopback
        traffic capture" in Wireshark).
      * Two PCs (Wired/Wireless LAN): Run receiver on PC-1 (note its IP via
        ipconfig, e.g., 192.168.1.10) and pass that IP to sender on PC-2.
        Capture on Ethernet/Wi-Fi adapter in Wireshark.
  - Wireshark Display Filter: udp.port == 5000

HOW TO RUN:
  1. Compile:
       g++ 3s.cpp -o 3s.exe -lws2_32
  2. Start Wireshark capture with filter: udp.port == 5000
  3. Terminal 1 (Receiver):
       .\3s.exe recv
  4. Terminal 2 (Sender - same PC):
       .\3s.exe send A 7 0              (7-bit ASCII 'A', no error)
       .\3s.exe send A 7 5              (7-bit ASCII 'A', flip bit 5)
       .\3s.exe send A 8 6              (8-bit ASCII 'A', flip bit 6)
     Or across 2 PCs (replace with Receiver's IP):
       .\3s.exe send A 7 5 192.168.1.10
  5. Verify output: Receiver detects bit 5/6 error, corrects it, and prints 'A'.
  6. In Wireshark: Expand UDP -> Data to inspect the transmitted codeword.
================================================================================
*/

#include <iostream>
#include <string>
#include <cstdlib>
#include <winsock2.h>
using namespace std;

const int PORT = 5000;

bool isParity(int i) {
    return i == 1 || i == 2 || i == 4 || i == 8;
}

string encodeHamming(unsigned char ch, int bits) {
    int code[13] = {}, total = bits + 4, j = 0;
    for (int i = 1; i <= total; i++)
        if (!isParity(i)) code[i] = (ch >> j++) & 1;

    for (int p = 1; p <= 8; p *= 2)
        for (int i = 1; i <= total; i++)
            if ((i & p) && i != p) code[p] ^= code[i];

    string s;
    for (int i = 1; i <= total; i++) s += char('0' + code[i]);
    return s;
}

void decodeHamming(const string& s) {
    int total = (int)s.size(), code[13] = {}, err = 0;
    if ((total != 11 && total != 12) || s.find_first_not_of("01") != string::npos) {
        cout << "Invalid Hamming codeword\n";
        return;
    }
    for (int i = 1; i <= total; i++) code[i] = s[i - 1] - '0';

    for (int p = 1; p <= 8; p *= 2) {
        int par = 0;
        for (int i = 1; i <= total; i++)
            if (i & p) par ^= code[i];
        if (par) err += p;
    }

    if (err == 0) cout << "No error detected.\n";
    else if (err <= total) {
        cout << "Error detected at bit position: " << err << "\n";
        code[err] ^= 1;
    } else {
        cout << "Uncorrectable error!\n";
        return;
    }

    int ch = 0, j = 0;
    cout << "Corrected Code: ";
    for (int i = 1; i <= total; i++) {
        cout << code[i];
        if (!isParity(i)) ch |= (code[i] << j++);
    }
    cout << "\nDecoded Char  : " << char(ch) << " (ASCII " << ch << ")\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n  3s.exe recv\n  3s.exe send <char> <7|8> [errPos] [peerIP]\n";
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
        cout << "Hamming Receiver listening on UDP port " << PORT << "...\n";
        while (true) {
            char buf[64];
            int n = recvfrom(sock, buf, sizeof(buf), 0, NULL, NULL);
            if (n <= 0) break;
            string code(buf, n);
            cout << "\nReceived Code : " << code << "\n";
            decodeHamming(code);
        }
    } else if (mode == "send" && argc >= 4) {
        unsigned char ch = argv[2][0];
        int bits = atoi(argv[3]);
        int err = (argc >= 5) ? atoi(argv[4]) : 0;
        const char* ip = (argc >= 6) ? argv[5] : "127.0.0.1";

        if ((bits != 7 && bits != 8) || err < 0 || err > bits + 4) {
            cout << "Invalid bits (use 7 or 8) or error position\n";
            return 1;
        }
        string code = encodeHamming(ch, bits);
        cout << "Original Code : " << code << "\n";
        if (err > 0) {
            code[err - 1] = (code[err - 1] == '0') ? '1' : '0';
            cout << "Flipped bit " << err << " -> " << code << "\n";
        }
        addr.sin_addr.s_addr = inet_addr(ip);
        sendto(sock, code.c_str(), (int)code.size(), 0, (sockaddr*)&addr, sizeof(addr));
        cout << "Sent to " << ip << ":" << PORT << "\n";
    } else {
        cout << "Invalid arguments\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}

/*
================================================================================
PRACTICAL 4: CRC ERROR DETECTION & RECOVERY (ARQ) + WIRESHARK
================================================================================
AIM:
  Write a program for error detection and correction (via retransmission)
  using CRC, and demonstrate captured packet traces using Wireshark in
  peer-to-peer mode.

THEORY:
  Cyclic Redundancy Check (CRC) treats binary data as a polynomial divided
  modulo-2 (XOR) by a generator polynomial G(x).
  - Generator used here: 1011 (x^3 + x + 1, degree k = 3).
  - Sender appends k zeros (000) to the data, divides by 1011, and appends the
    3-bit remainder to form the transmitted codeword.
  - Receiver divides the received codeword by 1011:
      * Remainder == 000 -> No error -> sends ACK.
      * Remainder != 000 -> Error detected -> sends NACK, triggering sender
        retransmission of the clean codeword (error recovery).

SETUP:
  - Compiler: MinGW g++ with Winsock (-lws2_32).
  - Peer-to-Peer Mode:
      * Loopback (1 PC): Receiver binds INADDR_ANY; sender uses 127.0.0.1.
      * Two PCs (LAN/Wi-Fi): Pass Receiver's IP as optional last argument.
  - Wireshark Display Filter: udp.port == 5001

HOW TO RUN:
  1. Compile:
       g++ 4s.cpp -o 4s.exe -lws2_32
  2. Open Wireshark -> Start capture with filter: udp.port == 5001
  3. Terminal 1 (Receiver):
       .\4s.exe recv
  4. Terminal 2 (Sender):
       .\4s.exe send 1011001 0          (No error -> ACK)
       .\4s.exe send 1011001 5          (Bit 5 corrupted -> NACK -> Retransmit -> ACK)
     Two PCs example:
       .\4s.exe send 1011001 5 192.168.1.10
  5. In Wireshark: Inspect corrupted packet, NACK, retransmitted codeword, and ACK.
================================================================================
*/

#include <iostream>
#include <string>
#include <cstdlib>
#include <winsock2.h>
using namespace std;

const int PORT = 5001;
const string GEN = "1011";

string crcRemainder(string data) {
    int g = (int)GEN.size();
    for (int i = 0; i <= (int)data.size() - g; i++)
        if (data[i] == '1')
            for (int j = 0; j < g; j++)
                data[i + j] = (data[i + j] == GEN[j]) ? '0' : '1';
    return data.substr(data.size() - (g - 1));
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n  4s.exe recv\n  4s.exe send <binaryData> [errPos] [peerIP]\n";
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
        cout << "CRC Receiver waiting on UDP port " << PORT << "...\n";
        while (true) {
            char buf[1024];
            sockaddr_in sender = {};
            int len = sizeof(sender);
            int n = recvfrom(sock, buf, sizeof(buf), 0, (sockaddr*)&sender, &len);
            if (n <= 0) break;

            string code(buf, n);
            cout << "\nReceived Codeword: " << code << "\n";

            string reply = "NACK";
            if (code.size() >= 4 && code.find_first_not_of("01") == string::npos &&
                crcRemainder(code) == "000") {
                cout << "CRC OK! Original Data: " << code.substr(0, code.size() - 3) << "\n";
                reply = "ACK";
            } else {
                cout << "CRC Error detected! Requesting retransmission...\n";
            }
            sendto(sock, reply.c_str(), (int)reply.size(), 0, (sockaddr*)&sender, len);
            cout << "Sent: " << reply << "\n";
        }
    } else if (mode == "send" && argc >= 3) {
        string data = argv[2];
        int err = (argc >= 4) ? atoi(argv[3]) : 0;
        const char* ip = (argc >= 5) ? argv[4] : "127.0.0.1";

        if (data.empty() || data.find_first_not_of("01") != string::npos ||
            err < 0 || err > (int)data.size() + 3) {
            cout << "Invalid binary data or error position\n";
            return 1;
        }

        string clean = data + crcRemainder(data + "000");
        string pkt = clean;
        cout << "Data: " << data << " | Generator: " << GEN << " | Codeword: " << clean << "\n";
        if (err > 0) {
            pkt[err - 1] = (pkt[err - 1] == '0') ? '1' : '0';
            cout << "Error injected at bit " << err << " -> " << pkt << "\n";
        }

        addr.sin_addr.s_addr = inet_addr(ip);
        DWORD timeout = 2500;
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

        for (int attempt = 1; attempt <= 3; attempt++) {
            cout << "Sending: " << pkt << "\n";
            sendto(sock, pkt.c_str(), (int)pkt.size(), 0, (sockaddr*)&addr, sizeof(addr));

            char buf[32];
            int n = recvfrom(sock, buf, sizeof(buf), 0, NULL, NULL);
            if (n > 0) {
                string reply(buf, n);
                cout << "Reply: " << reply << "\n";
                if (reply == "ACK") { cout << "Transmission successful!\n"; break; }
                pkt = clean; // Retransmit clean codeword on NACK
            } else {
                cout << "Timeout, retrying...\n";
            }
        }
    } else {
        cout << "Invalid command\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}

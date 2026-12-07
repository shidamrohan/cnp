/*
================================================================================
PRACTICAL 13: UDP BERKELEY SOCKETS FILE TRANSFER (SCRIPT, TEXT, AUDIO, VIDEO)
================================================================================
AIM:
  Write a program using UDP Berkeley Sockets for wired/wireless network to
  transfer Script, Text, Audio, and Video files between two machines, and
  demonstrate packet traces using Wireshark in peer-to-peer mode.

THEORY:
  UDP (User Datagram Protocol) is connectionless and unreliable (datagrams may
  be lost or reordered). To reliably transfer binary and text files over UDP,
  we add a lightweight Stop-and-Wait application layer:
  - START 0\n<type>      -> opens output file (recv_script.py, recv_sample.txt,
                           recv_audio.mp3, recv_video.mp4)
  - DATA <seq>\n<bytes>  -> writes 1024-byte binary chunk
  - END <seq>\n          -> closes output file
  - Receiver replies "ACK <seq>"; sender retries on timeout (2s).

SETUP:
  - Compiler: MinGW g++ with Winsock (-lws2_32).
  - Create sample files:
      'print("Hello UDP")' | Set-Content script.py
      "Hello UDP text" | Set-Content sample.txt
      [IO.File]::WriteAllBytes("audio.mp3", [byte[]](1..3000 | ForEach-Object { $_ % 256 }))
      [IO.File]::WriteAllBytes("video.mp4", [byte[]](1..5000 | ForEach-Object { $_ % 256 }))
  - Peer-to-Peer Mode: Receiver binds INADDR_ANY; sender defaults to 127.0.0.1
    or takes optional [peerIP] as 4th argument.
  - Wireshark Display Filter: udp.port == 5008

HOW TO RUN:
  1. Compile:
       g++ 13s.cpp -o 13s.exe -lws2_32
  2. Start Wireshark capture with filter: udp.port == 5008
  3. Terminal 1 (Receiver):
       .\13s.exe recv
  4. Terminal 2 (Sender):
       .\13s.exe send script script.py
       .\13s.exe send text sample.txt
       .\13s.exe send audio audio.mp3
       .\13s.exe send video video.mp4
     Two PCs example: .\13s.exe send text sample.txt 192.168.1.10
  5. Verify hashes match:
       (Get-FileHash script.py).Hash -eq (Get-FileHash recv_script.py).Hash
       (Get-FileHash sample.txt).Hash -eq (Get-FileHash recv_sample.txt).Hash
       (Get-FileHash audio.mp3).Hash -eq (Get-FileHash recv_audio.mp3).Hash
       (Get-FileHash video.mp4).Hash -eq (Get-FileHash recv_video.mp4).Hash
================================================================================
*/

#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <winsock2.h>
using namespace std;

const int PORT = 5008, CHUNK = 1024;

string outName(const string& type) {
    if (type == "script") return "recv_script.py";
    if (type == "text")   return "recv_sample.txt";
    if (type == "audio")  return "recv_audio.mp3";
    if (type == "video")  return "recv_video.mp4";
    return "";
}

bool sendWithAck(SOCKET sock, sockaddr_in& addr, const string& pkt, int seq) {
    string want = "ACK " + to_string(seq);
    for (int t = 0; t < 3; t++) {
        sendto(sock, pkt.data(), (int)pkt.size(), 0, (sockaddr*)&addr, sizeof(addr));
        char buf[32];
        int n = recvfrom(sock, buf, sizeof(buf), 0, NULL, NULL);
        if (n > 0 && string(buf, n) == want) return true;
        cout << "Retrying packet " << seq << "...\n";
    }
    return false;
}

void runReceiver(SOCKET sock) {
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        return;
    }
    cout << "UDP File Receiver waiting on port " << PORT << "...\n";

    ofstream file;
    int expected = 0;
    long long total = 0;

    while (true) {
        char buf[2048];
        sockaddr_in sender = {};
        int len = sizeof(sender);
        int n = recvfrom(sock, buf, sizeof(buf), 0, (sockaddr*)&sender, &len);
        if (n <= 0) continue;

        string pkt(buf, n);
        size_t nl = pkt.find('\n');
        if (nl == string::npos) continue;

        stringstream ss(pkt.substr(0, nl));
        string cmd;
        int seq;
        if (!(ss >> cmd >> seq)) continue;
        string body = pkt.substr(nl + 1);

        if (cmd == "START" && seq == 0 && !file.is_open()) {
            string name = outName(body);
            if (name.empty()) continue;
            file.open(name, ios::binary | ios::trunc);
            expected = 1;
            total = 0;
            cout << "\nReceiving -> " << name << "\n";
        } else if (cmd == "DATA" && file.is_open() && seq == expected) {
            file.write(body.data(), body.size());
            total += (long long)body.size();
            expected++;
            cout << "Packet " << seq << " received\n";
        } else if (cmd == "END" && file.is_open() && seq == expected) {
            file.close();
            cout << "Saved (" << total << " bytes)!\n";
        } else if (seq != expected - 1) {
            continue;
        }

        string ack = "ACK " + to_string(seq);
        sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&sender, len);
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Usage:\n  13s.exe recv\n  13s.exe send <script|text|audio|video> <file> [ip]\n";
        return 1;
    }

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    string mode = argv[1];
    if (mode == "recv") {
        runReceiver(sock);
    } else if (mode == "send" && argc >= 4) {
        string type = argv[2], fname = argv[3];
        const char* ip = (argc >= 5) ? argv[4] : "127.0.0.1";
        if (outName(type).empty()) { cout << "Invalid type\n"; return 1; }

        ifstream file(fname, ios::binary);
        if (!file) { cout << "File not found\n"; return 1; }

        sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(PORT);
        addr.sin_addr.s_addr = inet_addr(ip);

        DWORD timeout = 2000;
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

        if (!sendWithAck(sock, addr, "START 0\n" + type, 0)) {
            cout << "START failed\n"; return 1;
        }
        char buf[CHUNK];
        int seq = 1;
        long long total = 0;
        while (file.read(buf, CHUNK) || file.gcount() > 0) {
            int n = (int)file.gcount();
            string pkt = "DATA " + to_string(seq) + "\n";
            pkt.append(buf, n);
            if (!sendWithAck(sock, addr, pkt, seq)) { cout << "Transfer failed\n"; return 1; }
            cout << "Packet " << seq << " ACKed\n";
            total += n;
            seq++;
        }
        if (!sendWithAck(sock, addr, "END " + to_string(seq) + "\n", seq)) {
            cout << "END failed\n"; return 1;
        }
        cout << "Sent " << total << " bytes successfully!\n";
    } else {
        cout << "Invalid command\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}

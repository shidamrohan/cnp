/*
================================================================================
PRACTICAL 17: PROGRAM TO ANALYZE ETHERNET, IP, TCP, UDP PACKET FORMATS (PCAP)
================================================================================
AIM:
  Write a program to analyze packet formats captured through Wireshark for a
  wired network:
    1. Ethernet   2. IPv4   3. TCP   4. UDP

THEORY:
  Wireshark saves captures in standard .pcap format:
  - Global Header (24 bytes): Magic number (0xA1B2C3D4), version, link type (1 = Ethernet).
  - Per-Packet Header (16 bytes): Timestamp, captured length, original length.
  - Packet Data Layers:
      1. Ethernet II (14B): Dest MAC (6B) | Src MAC (6B) | EtherType (2B: 0x0800=IPv4)
      2. IPv4 (20B+): Version(4b) | IHL(4b) | TotalLen(16b) | ID(16b) | TTL(8b) |
                      Proto(8b: 6=TCP, 17=UDP, 1=ICMP) | Checksum(16b) | SrcIP | DstIP
      3. TCP (20B+): SrcPort(16b) | DstPort(16b) | Seq(32b) | Ack(32b) | DataOff | Flags | Win
      4. UDP (8B):   SrcPort(16b) | DstPort(16b) | Length(16b) | Checksum(16b)

SETUP:
  - Compiler: MinGW g++ (standard C++14, no extra libraries needed).
  - In Wireshark:
      1. Capture on active Ethernet/Wi-Fi adapter.
      2. Generate traffic: ping 8.8.8.8, curl https://example.com, nslookup example.com
      3. Filter: eth && ip && (tcp || udp || icmp)
      4. Export: File -> Export Specified Packets -> Save as "Wireshark/tcpdump/... - pcap"
         (IMPORTANT: Choose .pcap format, NOT .pcapng!).
      (A sample "capture.pcap" is already included in this folder.)

HOW TO RUN:
  1. Compile:
       g++ 17s.cpp -o 17s.exe
  2. Run on capture.pcap:
       .\17s.exe capture.pcap
  3. (Optional) Save output to text file:
       .\17s.exe capture.pcap > analysis_out.txt
================================================================================
*/

#include <iostream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <string>
#include <cstdint>
using namespace std;

typedef unsigned char BYTE;

unsigned int read16(const BYTE* p) { return (p[0] << 8) | p[1]; }

uint32_t read32(const BYTE* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) |
           (uint32_t(p[2]) << 8)  | uint32_t(p[3]);
}

void printMAC(const BYTE* p) {
    for (int i = 0; i < 6; i++) {
        if (i) cout << ":";
        cout << hex << setw(2) << setfill('0') << int(p[i]);
    }
    cout << dec << setfill(' ') << "\n";
}

void printIP(const BYTE* p) {
    cout << int(p[0]) << "." << int(p[1]) << "." << int(p[2]) << "." << int(p[3]) << "\n";
}

void analyzeTCP(const BYTE* p, int size) {
    if (size < 20) return;
    cout << "  [TCP] SrcPort: " << read16(p) << " | DstPort: " << read16(p + 2)
         << " | Seq: " << read32(p + 4) << " | Ack: " << read32(p + 8) << "\n"
         << "        HdrLen: " << (p[12] >> 4) * 4 << "B | Win: " << read16(p + 14)
         << " | Checksum: 0x" << hex << read16(p + 16) << dec << " | Flags: ";
    if (p[13] & 0x20) cout << "URG ";
    if (p[13] & 0x10) cout << "ACK ";
    if (p[13] & 0x08) cout << "PSH ";
    if (p[13] & 0x04) cout << "RST ";
    if (p[13] & 0x02) cout << "SYN ";
    if (p[13] & 0x01) cout << "FIN ";
    cout << "\n";
}

void analyzeUDP(const BYTE* p, int size) {
    if (size < 8) return;
    cout << "  [UDP] SrcPort: " << read16(p) << " | DstPort: " << read16(p + 2)
         << " | Length: " << read16(p + 4) << "B | Checksum: 0x"
         << hex << read16(p + 6) << dec << "\n";
}

void analyzeIP(const BYTE* p, int size) {
    if (size < 20) return;
    int ver = p[0] >> 4, hlen = (p[0] & 0x0F) * 4, tot = read16(p + 2), proto = p[9];
    if (ver != 4 || hlen < 20 || hlen > size) return;

    cout << "  [IPv4] HdrLen: " << hlen << "B | TotalLen: " << tot
         << "B | TTL: " << int(p[8]) << " | Proto: " << proto
         << (proto == 6 ? " (TCP)" : proto == 17 ? " (UDP)" : proto == 1 ? " (ICMP)" : "")
         << " | Checksum: 0x" << hex << read16(p + 10) << dec << "\n";
    cout << "         SrcIP: "; printIP(p + 12);
    cout << "         DstIP: "; printIP(p + 16);

    if (read16(p + 6) & 0x1FFF) return; // Skip non-first fragments
    int rem = min(size, tot) - hlen;
    if (proto == 6) analyzeTCP(p + hlen, rem);
    else if (proto == 17) analyzeUDP(p + hlen, rem);
}

void analyzeEthernet(const BYTE* p, int size) {
    if (size < 14) return;
    unsigned int type = read16(p + 12);
    cout << "  [Ethernet] DstMAC: "; printMAC(p);
    cout << "             SrcMAC: "; printMAC(p + 6);
    cout << "             EtherType: 0x" << hex << setw(4) << setfill('0') << type
         << dec << setfill(' ') << (type == 0x0800 ? " (IPv4)" : "") << "\n";
    if (type == 0x0800) analyzeIP(p + 14, size - 14);
}

int main(int argc, char* argv[]) {
    string fname = (argc >= 2) ? argv[1] : "capture.pcap";
    ifstream file(fname, ios::binary);
    if (!file) { cout << "Cannot open " << fname << "\n"; return 1; }

    uint32_t gh[6];
    if (!file.read((char*)gh, 24) ||
        (gh[0] != 0xA1B2C3D4 && gh[0] != 0xA1B23C4D) || (gh[5] & 0xFFFF) != 1) {
        cout << "Invalid or non-Ethernet .pcap file (do not use .pcapng)\n";
        return 1;
    }

    uint32_t ph[4];
    int count = 0;
    while (file.read((char*)ph, 16)) {
        uint32_t len = ph[2];
        if (len == 0 || len > 65535) break;
        vector<BYTE> pkt(len);
        if (!file.read((char*)pkt.data(), len)) break;

        cout << "\n=== Packet #" << ++count << " (Captured: " << len
             << "B, Original: " << ph[3] << "B) ===\n";
        analyzeEthernet(pkt.data(), (int)len);
    }
    cout << "\nTotal Packets Analyzed: " << count << "\n";
    return 0;
}
